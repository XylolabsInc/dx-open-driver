// SPDX-License-Identifier: GPL-2.0-only
// Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc.

#include <linux/sched/signal.h>
#include "dx_fast.h"

static int fast_require_v1(struct dxdev *dev)
{
	if (dxrt_queue_proto(dev) == DXRT_QUEUE_PROTO_V1)
		return 0;
	pr_warn_ratelimited(MODULE_NAME "%d: fast execution requires queue_proto=1 (V1)\n",
			    dev->id);
	return -EOPNOTSUPP;
}

/* Only the first page of the mapping is used for results. The driver never
 * reads that page. Plans and the engine's DMA addresses live in kernel RAM.
 */
struct dx_fast_state {
	struct dx_fast_window *window;
	dxrt_response_t *results;
	size_t bytes;
	u32 epoch, serial;
	bool failed;
	struct dx_fast_plan *plans[DX_FAST_PLANS];
};

void dxrt_fast_release(struct dxrt_file_ctx *ctx)
{
	struct dx_fast_state *s = ctx->fast;
	unsigned int i;

	if (!s) {
		atomic_dec(&ctx->dx->open_files);
		return;
	}
	for (i = 0; i < DX_FAST_PLANS; ++i)
		kfree(s->plans[i]);
	dx_fast_responses(ctx->binding, false);
	dx_fast_window_free(s->window);
	kvfree(s);
	atomic_set(&ctx->dx->open_files, 0);
}

int dxrt_fast_mmap(struct dxrt_file_ctx *ctx, struct vm_area_struct *vma)
{
	struct dxdev *dx = ctx->dx;
	struct dw_edma *dw __free(dx_pcie_io) = dx_pcie_io_begin(dx->id, ctx->binding);
	struct dx_fast_state *s;
	void *cpu;
	int ret;

	if (!dw || !dx_pcie_ready(dw))
		return -ENODEV;
	ret = fast_require_v1(dx);
	if (ret)
		return ret;
	/* mmap holds the mm write lock. Never wait behind a faulting ioctl. */
	if (!down_write_trylock(&ctx->fast_gate))
		return -EBUSY;
	ret = -EINVAL;
	if ((vma->vm_flags & (VM_READ | VM_WRITE)) != (VM_READ | VM_WRITE) ||
	    ctx->fast || ctx->owner_tgid != current->tgid ||
	    atomic_read(&ctx->terminating) || !ctx->fast_info.mem_size)
		goto out;
	ret = -EBUSY;
	if (atomic_cmpxchg(&dx->open_files, 1, -1) != 1)
		goto out;
	s = kvzalloc(sizeof(*s), GFP_KERNEL);
	if (!s) {
		ret = -ENOMEM;
		goto restore;
	}
	s->epoch = atomic_read(&dx->recovery_epoch);
	s->bytes = vma->vm_end - vma->vm_start;
	s->window = dx_fast_window_map(dw, vma, &cpu);
	if (IS_ERR(s->window)) {
		ret = PTR_ERR(s->window);
		kvfree(s);
		goto restore;
	}
	s->results = cpu;
	ctx->fast = s;
	dx_fast_responses(dw, true);
	ret = 0;
	goto out;
restore:
	atomic_set(&dx->open_files, 1);
out:
	up_write(&ctx->fast_gate);
	return ret;
}

static u32 fast_read_bytes(const struct dx_fast_plan *p)
{
	u32 i, bytes = 0;

	for (i = 0; i + 1 < p->count; i++)
		bytes += p->graph[i].output_arena;
	return bytes + p->graph[i].output_bytes;
}

static int fast_validate(struct dxrt_file_ctx *ctx, const struct dx_fast_plan *p)
{
	const u64 limit = ctx->fast_info.mem_size;
	u64 end = (u64)p->input_offset + p->input_bytes;
	u32 i;

	if (p->slot >= DX_FAST_PLANS || !p->count || p->count > DX_FAST_OPS ||
	    p->flags & ~(DX_FAST_SKIP_IN | DX_FAST_SKIP_OUT) ||
	    p->spin_us > DX_FAST_SPIN || !p->input_bytes || !p->input_offset ||
	    !IS_ALIGNED(p->input_offset | p->input_bytes, 64) ||
	    !IS_ALIGNED(p->input_va | p->output_va, 64) ||
	    !!p->input_va != !!p->output_va || end > limit ||
	    (p->count > 1 && ctx->fast_info.num_dma_ch < DX_PCIE_RESP_NUM))
		return -EINVAL;
	for (i = 0; i < p->count; ++i) {
		const struct dx_fast_graph *g = &p->graph[i];

		end += g->output_arena;
		if (!g->commands || !g->weight_bytes || !g->output_bytes ||
		    g->output_bytes > g->output_arena || end > limit ||
		    !IS_ALIGNED(g->cmd_offset | g->weight_offset | g->output_arena, 64) ||
		    g->cmd_offset + 960ULL * g->commands > limit ||
		    (u64)g->weight_offset + g->weight_bytes > limit)
			return -ERANGE;
	}
	/* Keep all command and weight reads outside the writable arena. */
	for (i = 0; i < p->count; ++i) {
		const struct dx_fast_graph *g = &p->graph[i];

		if ((g->cmd_offset < end &&
		     g->cmd_offset + 960ULL * g->commands > p->input_offset) ||
		    (g->weight_offset < end &&
		     (u64)g->weight_offset + g->weight_bytes > p->input_offset))
			return -ERANGE;
	}
	if (!p->input_va && PAGE_SIZE + (u64)p->input_bytes +
	    fast_read_bytes(p) > ctx->fast->bytes)
		return -ERANGE;
	return 0;
}

static int fast_submit(struct dxrt_file_ctx *ctx, dxrt_request_acc_t *req)
{
	struct dxdev *d = ctx->dx;
	int ret = get_queue_from_sched_op(d, N_BOUND_NORMAL, &req->queue);

	if (ret)
		return ret;
	if (atomic_read(&d->recovering) || dxrt_dev_state_errno(d) ||
	    !dx_pcie_ready(ctx->binding) ||
	    atomic_read(&d->recovery_epoch) != ctx->fast->epoch)
		return -EIO;
	switch (req->queue) {
	case DX_NORMAL_QUEUE0:
		return dxrt_npu_run_requset_acc(d, req, d->request_queue,
						&d->request_queue_mutex, req->queue);
	case DX_NORMAL_QUEUE1:
		return dxrt_npu_run_requset_acc(d, req, d->request_queue1,
						&d->request_queue1_mutex, req->queue);
	case DX_NORMAL_QUEUE2:
		return dxrt_npu_run_requset_acc(d, req, d->request_queue2,
						&d->request_queue2_mutex, req->queue);
	default:
		return -EINVAL;
	}
}

/* Firmware assigns the response channel. Completion order can differ
 * from submission order, even for requests using the same queue.
 */
static int fast_ready_channel(struct dxdev *d)
{
	int ch;

	for (ch = 0; ch < DX_PCIE_RESP_NUM; ++ch)
		if (atomic_read(&d->response_pending[ch]) > 0)
			return ch;
	return -1;
}

static bool fast_changed(struct dxrt_file_ctx *ctx)
{
	struct dxdev *d = ctx->dx;

	return fast_ready_channel(d) >= 0 ||
		atomic_read(&d->recovering) || dxrt_dev_state_errno(d) ||
		atomic_read(&d->recovery_epoch) != ctx->fast->epoch ||
		dx_pcie_detached(ctx->binding);
}

/* An accepted job must retire even when the caller is interrupted. Stop
 * spinning on pressure or a fatal signal and use a bounded drain wait.
 */
static int fast_reap(struct dxrt_file_ctx *ctx, u32 *ids, u32 submitted, u32 spin_us)
{
	struct dxdev *d = ctx->dx;
	dx_pcie_response_t r = {};
	u32 index;
	int ch;
	u64 end;

	if (spin_us) {
		end = ktime_get_ns() + (u64)spin_us * NSEC_PER_USEC;
		while (!fast_changed(ctx) && !need_resched() &&
		       !fatal_signal_pending(current) && ktime_get_ns() < end)
			cpu_relax();
	}
	if (!wait_event_timeout(d->response_wq[0], fast_changed(ctx),
				msecs_to_jiffies(3000)))
		return -ETIMEDOUT;
	if (!dx_pcie_ready(ctx->binding) || atomic_read(&d->recovering) ||
	    dxrt_dev_state_errno(d) || atomic_read(&d->recovery_epoch) != ctx->fast->epoch)
		return -EIO;
	ch = fast_ready_channel(d);
	if (ch < 0 || dx_pcie_dequeue_response(d->id, ch, &r))
		return -ENODATA;
	atomic_dec_if_positive(&d->response_pending[ch]);
	if (!r.req_id || r.proc_id != ctx->owner_tgid || r.dma_ch != ch ||
	    r.status || r.model_type)
		return -EPROTO;
	for (index = 0; index < submitted; index++)
		if (ids[index] == r.req_id)
			break;
	if (index == submitted)
		return -EPROTO;
	ids[index] = 0;
	ctx->fast->results[index] = (dxrt_response_t) {
		.req_id = r.req_id, .inf_time = r.inf_time, .argmax = r.argmax,
		.model_type = r.model_type, .status = r.status,
		.ppu_filter_num = r.ppu_filter_num, .proc_id = r.proc_id,
		.queue = r.queue, .dma_ch = r.dma_ch,
		.ddr_rd_bw = r.ddr_rd_bw, .ddr_wr_bw = r.ddr_wr_bw,
	};
	return 0;
}

static int fast_execute(struct dxrt_file_ctx *ctx, const struct dx_fast_plan *p)
{
	struct dx_fast_state *s = ctx->fast;
	u64 base = ctx->fast_info.mem_addr;
	u32 start = p->input_offset + p->input_bytes;
	u32 offset = start, submitted = 0, retired = 0, ids[DX_FAST_OPS];
	int ret = 0;

	if (!(p->flags & DX_FAST_SKIP_IN)) {
		ret = dx_fast_transfer(ctx->binding, s->window, ctx,
					base + p->input_offset, p->input_va, PAGE_SIZE,
					p->input_bytes, true, p->spin_us);
		if (ret)
			return ret;
	}
	for (;;) {
		while (!ret && submitted < p->count && submitted - retired < DX_PCIE_RESP_NUM) {
			const struct dx_fast_graph *g = &p->graph[submitted];
			int ch = submitted % DX_PCIE_RESP_NUM;
			dxrt_request_acc_t req = {
				.proc_id = ctx->owner_tgid, .dma_ch = ch,
				/* The input range ends where this output starts, so it
				 * includes the gap before this arena. */
				.input = { .base = base, .offset = p->input_offset,
					   .size = offset - p->input_offset },
				.output = { .base = base, .offset = offset,
					    .size = g->output_bytes },
				.model_cmds = g->commands, .cmd_offset = g->cmd_offset,
				.weight_offset = g->weight_offset,
			};

			if (fatal_signal_pending(current) || atomic_read(&ctx->terminating)) {
				ret = -EINTR;
				break;
			}
			if (!++s->serial)
				++s->serial;
			req.req_id = s->serial;
			ret = fast_submit(ctx, &req);
			if (ret)
				break;
			ids[submitted] = req.req_id;
			offset += g->output_arena;
			submitted++;
		}
		if (retired == submitted)
			break;
		{
			int err = fast_reap(ctx, ids, submitted,
					    ret ? 0 : p->spin_us);
			if (!ret)
				ret = err;
		}
		retired++;
	}
	if (ret || (p->flags & DX_FAST_SKIP_OUT))
		return ret;
	if (atomic_read(&ctx->dx->recovery_epoch) != s->epoch ||
	    atomic_read(&ctx->dx->recovering) || dxrt_dev_state_errno(ctx->dx))
		return -EIO;
	return dx_fast_transfer(ctx->binding, s->window, ctx, base + start,
				p->output_va, PAGE_SIZE + p->input_bytes,
				fast_read_bytes(p), false, p->spin_us);
}

static long fast_command(struct dxrt_file_ctx *ctx, unsigned int cmd, unsigned long arg)
{
	struct dxdev *d = ctx->dx;
	struct dx_fast_state *s = ctx->fast;
	struct dx_fast_plan *p;
	int ret;

	static_assert(sizeof(struct dx_fast_caps) == 24);
	static_assert(sizeof(struct dx_fast_plan) == 808);
	static_assert(sizeof(dxrt_response_t) == 40);
	static_assert(sizeof(dxrt_response_t) * DX_FAST_OPS <= PAGE_SIZE);
	if (!current->mm || ctx->owner_tgid != current->tgid || atomic_read(&ctx->terminating))
		return -ECANCELED;
	if (cmd == DXRT_IOCTL_FAST_CAPS) {
		struct dx_fast_caps caps = { DX_FAST_VERSION, DX_FAST_OPS, DX_FAST_PLANS,
			DX_FAST_MAP, DX_FAST_SPIN, ctx->fast_info.num_dma_ch };

		if (!ctx->fast_info.mem_size)
			return -EOPNOTSUPP;
		return copy_to_user((void __user *)arg, &caps, sizeof(caps)) ? -EFAULT : 0;
	}
	if (!s || s->failed || dxrt_dev_state_errno(d) || atomic_read(&d->recovering) ||
	    s->epoch != atomic_read(&d->recovery_epoch))
		return -EIO;
	if (cmd == DXRT_IOCTL_FAST_PLAN) {
		p = memdup_user((void __user *)arg, sizeof(*p));
		if (IS_ERR(p))
			return PTR_ERR(p);
		ret = fast_validate(ctx, p);
		if (ret) {
			kfree(p);
			return ret;
		}
		kfree(s->plans[p->slot]);
		s->plans[p->slot] = p;
		return 0;
	}
	if (arg >= DX_FAST_PLANS || !(p = s->plans[arg]) ||
	    (cmd == DXRT_IOCTL_EXEC_BATCH) != (p->count > 1))
		return -EINVAL;
	ret = fast_execute(ctx, p);
	if (ret)
		s->failed = true;
	return ret == -ERESTARTSYS ? -EINTR : ret;
}

long dxrt_fast_ioctl(struct dxrt_file_ctx *ctx, unsigned int cmd, unsigned long arg)
{
	struct dw_edma *dw __free(dx_pcie_io) = dx_pcie_io_begin(ctx->dx->id, ctx->binding);
	long ret;

	if (!dw || !dx_pcie_ready(dw))
		return -ENODEV;
	if (dxrt_queue_proto_current() == DXRT_QUEUE_PROTO_V2)
		return -EOPNOTSUPP;
	if (!down_write_trylock(&ctx->fast_gate))
		return -EBUSY;
	ret = fast_command(ctx, cmd, arg);
	up_write(&ctx->fast_gate);
	return ret;
}
