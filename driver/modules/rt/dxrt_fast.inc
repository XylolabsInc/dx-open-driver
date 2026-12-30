// SPDX-License-Identifier: GPL-2.0-only
// Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc.

#include <linux/hrtimer.h>
#include <linux/moduleparam.h>
#include <linux/pm_qos.h>
#include <linux/version.h>
#include <linux/sched/signal.h>
#include "dx_fast.h"
#include "dx_fast_trace.h"

/* Dispatch options for the ABI 3 ioctls, read once per call. Each bit is
 * independent unless noted; fast_opt=0 restores the dxm1-open 3.0.0 sequence.
 */
enum {
	FAST_OPT_SUBMIT = 1U << 0,	/* cached queue geometry, fewer MMIO reads */
	FAST_OPT_RESP = 1U << 1,	/* 64-bit response reads, no bandwidth words */
	FAST_OPT_PDMA = 1U << 2,	/* polled eDMA on the coherent window */
	FAST_OPT_OVERLAP = 1U << 3,	/* H2D overlaps the queue lock (needs PDMA) */
	FAST_OPT_RPOLL = 1U << 4,	/* poll the response slot while spinning */
	/* 1U << 5 is not used. */
	FAST_OPT_PRIO = 1U << 6,	/* request prior = N_PRIORITY_HIGH */
	FAST_OPT_BOUND = 1U << 7,	/* request bound = fast_bound */
	FAST_OPT_NOACK = 1U << 8,	/* do not wait for the enqueue ACK */
	/* Polled scatter-gather eDMA for registered buffers. Off by default
	 * until the polled and dmaengine hashes match on the target host. */
	FAST_OPT_PSG = 1U << 9,
};

#define FAST_OPT_DEFAULT (FAST_OPT_SUBMIT | FAST_OPT_RESP | FAST_OPT_PDMA | FAST_OPT_OVERLAP | \
			  FAST_OPT_RPOLL | FAST_OPT_PRIO | FAST_OPT_NOACK)
static uint fast_opt = FAST_OPT_DEFAULT;
module_param(fast_opt, uint, 0644);
MODULE_PARM_DESC(fast_opt, "Fast ABI dispatch options (bitmask, default 0x15f, 0 = 3.0.0 behaviour, 0x200 = polled SG for registered buffers)");
static uint fast_bound = N_BOUND_INF_ONLY_NPU0;
module_param(fast_bound, uint, 0644);
MODULE_PARM_DESC(fast_bound, "npu_bound_op used with fast_opt bit 7");
static int fast_qos_us = -1;
module_param(fast_qos_us, int, 0644);
MODULE_PARM_DESC(fast_qos_us, "CPU wakeup latency limit (us) held while a fast window is mapped, -1 = none");
static uint fast_keepalive_us;
module_param(fast_keepalive_us, uint, 0644);
MODULE_PARM_DESC(fast_keepalive_us, "Read one message-RAM word at this period (us) for 20 ms after each fast call, 0 = off");
static int fast_keepalive_cpu = -1;
module_param(fast_keepalive_cpu, int, 0644);
MODULE_PARM_DESC(fast_keepalive_cpu, "CPU that runs the keep-alive timer, -1 = the calling CPU");
/* Test hook, one shot: 1 fails the next accepted reply as if the firmware
 * had returned an error status (dx_dma fast_dma_fault aborts a DMA block).
 */
static uint dx_fast_fault;
module_param_named(fast_fault, dx_fast_fault, uint, 0644);
MODULE_PARM_DESC(fast_fault, "Test only: 1 = fail the next reply (one shot)");
static uint fast_trace;
module_param(fast_trace, uint, 0644);
MODULE_PARM_DESC(fast_trace, "Copy per-call phase stamps to byte 2048 of the results page");

#define FAST_RP_RING 8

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
/* A reply taken from the response slot, kept until its ISR copy arrives
 * so the two can be compared.
 */
struct dx_fast_rp {
	u32 id, inf_time, proc_id;
	s32 status;
	u16 argmax;
};

/* Only firmware work may span ioctls. No task-owned lock, DMA mapping
 * borrow or live PCI operation is carried across the return to userspace.
 * The file gate prevents a pending plan from being replaced.
 */
struct dx_fast_job {
	const struct dx_fast_plan *plan;
	u32 opts, offset, submitted, retired, result_base;
	u32 ids[DX_FAST_OPS];
};

struct dx_fast_state {
	struct dx_fast_job job;
	u32 queue_gen, normal_queue;
	bool queue_cached;
	u8 response_mode;
	struct dx_fast_window *window;
	dxrt_response_t *results;
	size_t bytes;
	u32 epoch;
	bool failed;
	/* The window may still be a DMA target (a polled block did not stop). */
	bool keep_window;
	long keep_seq;		/* dx_fast_quiesce_seq() after the last failed stop */
	/* Per-queue geometry (FAST_OPT_SUBMIT), dropped when SCHEDULE runs. */
	u32 capacity[DX_NORMAL_QUEUE_MAX], geom_ok, geom_gen;
	bool mmio64;
	u32 bar_ns;
	/* Response slots that already carried one of our replies (RPOLL),
	 * replies taken from the slot whose ISR copy is still due, and a
	 * session-wide stop if the two ever disagree.
	 */
	bool rp_seen[DX_PCIE_RESP_NUM], rp_off;
	int rp_ch;
	u32 rp_queue, rp_pending;
	struct dx_fast_rp rp_done[FAST_RP_RING];
	struct pm_qos_request qos;
	/* Keep-alive reads between calls (fast_keepalive_us). */
	struct hrtimer ka;
	u32 __iomem *ka_word;
	struct dxdev *ka_dev;
	struct dw_edma *ka_dw;
	u64 ka_last;
	bool ka_on;
	struct dx_fast_plan *plans[DX_FAST_PLANS];
};

static bool fast_alive(struct dxrt_file_ctx *ctx);
static void fast_drain(struct dxrt_file_ctx *ctx);
static void fast_timeout(struct dxrt_file_ctx *ctx);

bool dxrt_fast_busy(struct dxrt_file_ctx *ctx)
{
	return ctx->fast && ctx->fast->job.plan;
}

static int fast_poll_word(u32 __iomem *word, u32 value, bool equal, bool tight);

static dxrt_queue_t __iomem *fast_queue(struct dxdev *d, u32 q, struct mutex **lock)
{
	switch (q) {
	case DX_NORMAL_QUEUE0:
		*lock = &d->request_queue_mutex;
		return d->request_queue;
	case DX_NORMAL_QUEUE1:
		*lock = &d->request_queue1_mutex;
		return d->request_queue1;
	case DX_NORMAL_QUEUE2:
		*lock = &d->request_queue2_mutex;
		return d->request_queue2;
	default:
		return NULL;
	}
}

/* One-time MMIO probe: mean latency of a 32-bit message-RAM read, and
 * whether a 64-bit read returns the same constant pair as two 32-bit reads.
 */
static void fast_probe(struct dx_fast_state *s, struct dxdev *d)
{
	dxrt_queue_t __iomem *q = d->request_queue;
	u32 cap, size, i;
	u64 t0, pair;

	if (!q)
		return;
	t0 = ktime_get_ns();
	for (i = 0; i < 16; i++)
		cap = readl(&q->max_count);
	s->bar_ns = (ktime_get_ns() - t0) / 16;
	size = readl(&q->elem_size);
	BUILD_BUG_ON(offsetof(dxrt_queue_t, elem_size) != offsetof(dxrt_queue_t, max_count) + 4);
	BUILD_BUG_ON(offsetof(dxrt_queue_t, max_count) % 8 || offsetof(dxrt_queue_t, rear) % 8);
	pair = readq(&q->max_count);
	s->mmio64 = pair == ((u64)size << 32 | cap) && cap && cap != U32_MAX;
}

/* Periodic MMIO reads keep the PCIe/DMA path out of its idle state while
 * the host computes between dependent graphs. Stops 20 ms after the last
 * call, on recovery, or when the parameter is cleared.
 */
static u32 fast_ka_period(void)
{
	u32 period = READ_ONCE(fast_keepalive_us);

	return period ? max(period, 5U) : 0;	/* at most 200 kHz */
}

static enum hrtimer_restart fast_ka_fire(struct hrtimer *t)
{
	struct dx_fast_state *s = container_of(t, struct dx_fast_state, ka);
	struct dxdev *d = s->ka_dev;
	u32 period = fast_ka_period();
	struct dw_edma *dw;

	if (!period || ktime_get_ns() - READ_ONCE(s->ka_last) > 20 * NSEC_PER_MSEC ||
	    atomic_read(&d->recovering) || dxrt_dev_state_errno(d) ||
	    atomic_read(&d->recovery_epoch) != s->epoch)
		goto stop;
	dw = dx_pcie_io_begin(d->id, s->ka_dw);
	if (!dw)
		goto stop;
	if (dx_pcie_ready(dw))
		(void)readl(s->ka_word);
	dx_pcie_io_end(dw);
	hrtimer_forward_now(t, ns_to_ktime((u64)period * NSEC_PER_USEC));
	return HRTIMER_RESTART;
stop:
	WRITE_ONCE(s->ka_on, false);
	return HRTIMER_NORESTART;
}

static void fast_ka_start(void *arg)
{
	struct dx_fast_state *s = arg;

	hrtimer_start(&s->ka, ns_to_ktime((u64)fast_ka_period() * NSEC_PER_USEC),
		      HRTIMER_MODE_REL_PINNED);
}

/* A timer on the calling CPU interrupts that CPU's polling and host math;
 * fast_keepalive_cpu moves it to a spare CPU. The IPI is synchronous so no
 * arming can be in flight when release cancels the timer.
 */
static void fast_ka_arm(struct dx_fast_state *s)
{
	int cpu;

	if (!fast_ka_period() || !s->ka_word)
		return;
	WRITE_ONCE(s->ka_last, ktime_get_ns());
	if (READ_ONCE(s->ka_on))
		return;
	cpu = READ_ONCE(fast_keepalive_cpu);
	WRITE_ONCE(s->ka_on, true);
	if (cpu >= 0 && cpu < nr_cpu_ids && cpu_online(cpu) && cpu != raw_smp_processor_id()) {
		if (smp_call_function_single(cpu, fast_ka_start, s, 1))
			WRITE_ONCE(s->ka_on, false);
	} else {
		fast_ka_start(s);
	}
}

/* Balance SCHEDULE adds when an owner dies without issuing DELETE. */
static void fast_unschedule(struct dxrt_file_ctx *ctx)
{
	struct dxdev *d = ctx->dx;
	dxrt_message_t msg = {
		.cmd = DXRT_CMD_SCHEDULE, .sub_cmd = DX_SCHED_DELETE,
		.size = sizeof(npu_bound_op),
	};
	dx_shced_data data = {};
	u32 bound;

	for (bound = 0; bound < N_BOUND_INF_MAX; ++bound) {
		int refs = atomic_read(&ctx->sched_refs[bound]);

		if (!refs || !fast_alive(ctx) ||
		    get_queue_from_sched_op(d, bound, &data.queue))
			continue;
		data.bound = bound;
		while (refs-- > 0) {
			int ret = delete_matching_queue(d, bound);

			if (ret == -EBUSY) {
				cond_resched();
				continue;
			}
			if (!ret && fast_alive(ctx)) {
				disable_queue(d, data.queue);
				atomic_inc(&d->sched_gen);
				if (dxrt_schedule_notify_binding(d, NULL, &msg, data, false))
					pr_warn("dx_fast: failed to remove schedule %u\n", bound);
			}
			break;
		}
	}
}

void dxrt_fast_release(struct dxrt_file_ctx *ctx, bool live)
{
	struct dx_fast_state *s = ctx->fast;
	unsigned int i;

	hrtimer_cancel(&s->ka);
	if (live && fast_alive(ctx)) {
		/* The final release also covers a close racing SUBMIT or a VMA
		 * that outlived its fd. Never touch another device at this minor.
		 */
		dxrt_fast_flush(ctx);
		if (s->rp_pending && fast_alive(ctx)) {
			u64 end = ktime_get_ns() + 100 * NSEC_PER_MSEC;

			do {
				fast_drain(ctx);
				if (!s->rp_pending || !fast_alive(ctx))
					break;
				usleep_range(50, 100);
			} while (ktime_get_ns() < end);
			/* Those requests already retired through the slot; a late
			 * ISR copy is stale and the next session drops it. Nothing
			 * is left running, so there is nothing to fence. */
			if (s->rp_pending)
				pr_warn_ratelimited("dx_fast: %u slot replies closed without their ISR copy\n",
						    s->rp_pending);
		}
		for (i = 0; i < DX_NORMAL_QUEUE_MAX && fast_alive(ctx); i++) {
			struct mutex *lock;
			dxrt_queue_t __iomem *q = fast_queue(ctx->dx, i, &lock);

			if (!q)
				continue;
			mutex_lock(lock);
			if (ctx->dx->fast_ack_due[i]) {
				if (fast_poll_word(&q->irq_done, 1, false, true))
					fast_timeout(ctx);
				ctx->dx->fast_ack_due[i] = false;
			}
			mutex_unlock(lock);
		}
		fast_unschedule(ctx);
	} else if (dx_ft_on(ctx->dx->id)) {
		WRITE_ONCE(dx_fast_tr[ctx->dx->id].armed, false);
	}
	if (cpu_latency_qos_request_active(&s->qos))
		cpu_latency_qos_remove_request(&s->qos);
	for (i = 0; i < DX_FAST_PLANS; ++i)
		kfree(s->plans[i]);
	dx_fast_responses(ctx->binding, 0);
	/* Held until a later channel reset when a polled transfer could not
	 * be stopped; ctx->binding stays referenced until the file is gone. */
	dx_fast_window_retire(ctx->binding, s->window, s->keep_window, s->keep_seq);
	kvfree(s);
	ctx->fast = NULL;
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
	fast_probe(s, dx);
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 13, 0)
	hrtimer_setup(&s->ka, fast_ka_fire, CLOCK_MONOTONIC, HRTIMER_MODE_REL);
#else
	hrtimer_init(&s->ka, CLOCK_MONOTONIC, HRTIMER_MODE_REL);
	s->ka.function = fast_ka_fire;
#endif
	s->ka_dev = dx;
	s->ka_dw = ctx->binding;
	s->ka_word = dx->request_queue ? &dx->request_queue->max_count : NULL;
	/* The session is now the only user: no earlier reply may reach it.
	 * Counters first: a reply racing in leaves a count without an entry,
	 * which fast_drain() resets, never an entry without a count. */
	dxrt_clear_all_pending(dx);
	dx_pcie_clear_response_queue(dx->id);
	/* Completion IRQs land on fixed CPUs; a deep C-state there delays
	 * every DMA and reply interrupt of the session. */
	if (READ_ONCE(fast_qos_us) >= 0)
		cpu_latency_qos_add_request(&s->qos, READ_ONCE(fast_qos_us));
	ctx->fast = s;
	s->response_mode = 1;
	dx_fast_responses(dw, s->response_mode);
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

static bool fast_alive(struct dxrt_file_ctx *ctx)
{
	struct dxdev *d = ctx->dx;

	return !atomic_read(&d->recovering) && !dxrt_dev_state_errno(d) &&
	       dx_pcie_ready(ctx->binding) &&
	       atomic_read(&d->recovery_epoch) == ctx->fast->epoch;
}

/* Firmware has no per-request cancel. Fence the device on an unretired
 * request instead of handing possibly live device DRAM to a legacy client.
 * The existing recovery command remains available in FW_HANG.
 */
static void fast_timeout(struct dxrt_file_ctx *ctx)
{
	struct dxdev *d = ctx->dx;

	spin_lock(&d->recovery_lock);
	if (fast_alive(ctx) && atomic_cmpxchg(&d->dev_state, DXRT_STATE_READY,
					     DXRT_STATE_FW_HANG) == DXRT_STATE_READY) {
		atomic_set(&d->last_recovery_reason, DX_RECOVERY_REASON_FW_TIMEOUT);
		dx_pcie_enqueue_event_response(d->id, ERR_FW_TIMEOUT);
	}
	spin_unlock(&d->recovery_lock);
}

/* Poll an MMIO word for a value (or its absence) with the 3.0.0 budget of
 * about one second. Without FAST_OPT_SUBMIT every miss waits 1 us, as the
 * stock helpers do; with it the read latency itself paces the loop.
 */
static int fast_poll_word(u32 __iomem *word, u32 value, bool equal, bool tight)
{
	u64 deadline = ktime_get_ns() + NSEC_PER_SEC;

	for (;;) {
		u32 v = readl(word);

		if (v == U32_MAX)	/* surprise removal or a dead link */
			return -ENODEV;
		if ((v == value) == equal)
			return 0;
		if (ktime_get_ns() > deadline)
			return -ETIMEDOUT;
		if (tight)
			cpu_relax();
		else
			udelay(1);
	}
}

/* Queue handshake, split so the host-to-device copy can run during the
 * lock round trip. Matches dxrt_npu_run_requset_acc() step for step when
 * no option is set.
 */
static int fast_lock(struct dxrt_file_ctx *ctx, dxrt_queue_t __iomem *q, u32 queue, u32 opts)
{
	struct dx_fast_state *s = ctx->fast;
	struct dxdev *d = ctx->dx;
	int dev = d->id, ret;

	if (opts & FAST_OPT_SUBMIT) {
		u32 gen = atomic_read(&d->sched_gen);

		if (s->geom_gen != gen) {
			s->geom_ok = 0;
			s->geom_gen = gen;
		}
		if (!(s->geom_ok & BIT(queue))) {
			u32 size = readl(&q->elem_size), cap = readl(&q->max_count);

			/* dxrt_enqueue() refuses a disabled queue the same way. */
			if (!readl(&q->enable))
				return -EINVAL;
			if (size != sizeof(dxrt_request_acc_t) || !cap ||
			    cap > sizeof(q->buffer) / sizeof(dxrt_request_acc_t))
				return -EIO;
			s->capacity[queue] = cap;
			s->geom_ok |= BIT(queue);
		}
	} else if (dxrt_is_queue_full(q)) {
		return -EBUSY;
	}
	if (d->fast_ack_due[queue]) {
		ret = fast_poll_word(&q->irq_done, 1, false, true);
		/* Reported once: never make every later lock wait for it again. */
		d->fast_ack_due[queue] = false;
		if (ret) {
			pr_err("dx_fast: previous enqueue never acknowledged (%d)\n", ret);
			fast_timeout(ctx);
			return ret;
		}
	}
	dx_ft_stamp(dev, DX_FT_SUB_FULL);
	dxrt_lock_queue(q);
	if (dx_fast_notify(ctx->binding, queue, 1))
		return -ENODEV;	/* not ready (teardown): no doorbell was rung */
	dx_ft_stamp(dev, DX_FT_SUB_LOCKBELL);
	ret = fast_poll_word(&q->flag, 1, true, opts & FAST_OPT_SUBMIT);
	dx_ft_stamp(dev, DX_FT_SUB_LOCKED);
	if (ret) {
		/* As dxrt_npu_run_requset_acc(): leave it; an UNLOCK doorbell
		 * without an enqueue is not part of the firmware protocol. */
		pr_err("dx_fast: queue lock not acknowledged (%d)\n", ret);
		fast_timeout(ctx);
		return ret;
	}
	return 0;
}

static void fast_unlock(struct dxrt_file_ctx *ctx, dxrt_queue_t __iomem *q, u32 queue)
{
	dxrt_unlock_queue(q);
	(void)dx_fast_notify(ctx->binding, queue, 0);
}

static int fast_post(struct dxrt_file_ctx *ctx, dxrt_queue_t __iomem *q, u32 queue,
		     dxrt_request_acc_t *req, u32 opts, struct dx_fast_xfer *x,
		     u32 spin_us, bool *posted)
{
	struct dx_fast_state *s = ctx->fast;
	int dev = ctx->dx->id, ret, copy_err = 0;

	if (!(opts & FAST_OPT_SUBMIT)) {
		if (x && x->active)
			copy_err = dx_fast_pdma_wait(ctx->binding, x, spin_us);
		if (!fast_alive(ctx)) {
			ret = -EIO;
			goto out;
		}
		ret = dxrt_enqueue(q, req);
	} else {
		u32 rear, count, access;
		u64 pair;

		/* Host and firmware both update the indices: read them under
		 * the lock, but trust the geometry read at session start.
		 */
		if (s->mmio64) {
			pair = readq(&q->rear);
			rear = lower_32_bits(pair);
			count = upper_32_bits(pair);
		} else {
			rear = readl(&q->rear);
			count = readl(&q->count);
		}
		/* Fetch all shared words while H2D is running. A read after
		 * the first request write would flush the posted writes.
		 */
		access = readl(&q->acces_count);
		if (x && x->active) {
			copy_err = dx_fast_pdma_wait(ctx->binding, x, spin_us);
			if (!fast_alive(ctx)) {
				ret = -EIO;
				goto out;
			}
		}
		if (count >= s->capacity[queue]) {
			pr_warn_ratelimited("dx_fast: queue %u full (count %u)\n", queue, count);
			ret = -EBUSY;
			goto out;
		}
		if (rear >= s->capacity[queue]) {
			ret = -EIO;
			goto out;
		}
		dx_memcpy_toio32((u8 __iomem *)q + offsetof(dxrt_queue_t, buffer) +
				 rear * sizeof(*req), req, sizeof(*req));
		wmb();
		writel((rear + 1) % s->capacity[queue], &q->rear);
		writel(access + 1, &q->acces_count);
		writel(count + 1, &q->count);
		wmb();
		dxrt_enqueue_irq_notify(q);
		ret = 0;
	}
out:
	dx_ft_stamp(dev, DX_FT_SUB_ENQ);
	fast_unlock(ctx, q, queue);
	dx_ft_stamp(dev, DX_FT_SUB_UNLOCK);
	if (ret)
		return ret;
	/* Even if the ACK times out this request is now firmware-owned. */
	*posted = true;
	if (opts & FAST_OPT_NOACK) {
		/* The firmware clears irq_done once it has taken the request;
		 * the next lock on this queue (fast or legacy) checks it. */
		ctx->dx->fast_ack_due[queue] = true;
		return copy_err;
	}
	if (!(opts & FAST_OPT_SUBMIT))
		udelay(1);	/* dxrt_enqueue_irq_done() waits before its first read */
	if (fast_poll_word(&q->irq_done, 1, false, opts & FAST_OPT_SUBMIT)) {
		pr_err("enqueue interrupt handshake timeout(%d)\n", req->req_id);
		return -EINVAL;
	}
	dx_ft_stamp(dev, DX_FT_SUB_IRQDONE);
	return copy_err;
}

/* @x, when set, is a host-to-device copy still in flight. It must finish
 * before the request becomes visible, so wait for it inside the lock. Once
 * the lock is held the request is posted even if that copy failed (the
 * firmware protocol has no unlock without an enqueue); the copy error is
 * returned with *@posted set so the caller reaps the reply before failing.
 */
static int fast_submit(struct dxrt_file_ctx *ctx, dxrt_request_acc_t *req, u32 opts,
		       struct dx_fast_xfer *x, u32 spin_us, bool *posted)
{
	struct dxdev *d = ctx->dx;
	dxrt_queue_t __iomem *q;
	struct mutex *lock;
	struct dx_fast_state *s = ctx->fast;
	u32 gen = atomic_read(&d->sched_gen);
	int ret = -ENOENT;

	if (opts & FAST_OPT_BOUND) {
		u32 bound = READ_ONCE(fast_bound);

		if (bound < N_BOUND_INF_MAX) {
			ret = get_queue_from_sched_op(d, bound, &req->queue);
			if (!ret)
				req->bound = bound;
		}
	}
	if (ret) {
		if (s->queue_cached && s->queue_gen == gen) {
			req->queue = s->normal_queue;
			ret = 0;
		} else {
			ret = get_queue_from_sched_op(d, N_BOUND_NORMAL, &req->queue);
			if (!ret) {
				s->normal_queue = req->queue;
				s->queue_gen = gen;
				s->queue_cached = true;
			}
		}
	}
	if (opts & FAST_OPT_PRIO)
		req->prior = N_PRIORITY_HIGH;

	dx_ft_stamp(d->id, DX_FT_SUB_START);
	if (!ret && !fast_alive(ctx))
		ret = -EIO;
	q = ret ? NULL : fast_queue(d, req->queue, &lock);
	if (!ret && !q)
		ret = req->queue > DX_NORMAL_QUEUE2 ? -EINVAL : -ENODEV;
	if (ret)
		return ret;
	mutex_lock(lock);
	ret = fast_lock(ctx, q, req->queue, opts);
	if (!ret)
		ret = fast_post(ctx, q, req->queue, req, opts, x, spin_us, posted);
	mutex_unlock(lock);
	return ret;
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

/* rpoll is only used while the ring has a free entry. */
static void fast_rp_remember(struct dx_fast_state *s, const dx_pcie_response_t *r)
{
	u32 i;

	for (i = 0; i < FAST_RP_RING; i++) {
		if (!s->rp_done[i].id) {
			s->rp_done[i] = (struct dx_fast_rp) {
				.id = r->req_id, .inf_time = r->inf_time,
				.proc_id = r->proc_id, .status = r->status,
				.argmax = r->argmax,
			};
			s->rp_pending++;
			return;
		}
	}
}

/* @r is a queued ISR copy. If its id was taken from the slot, compare the
 * two reads and consume the entry. A mismatch stops slot polling for the
 * session; an error the slot read missed fails the session.
 */
static bool fast_rp_take(struct dxrt_file_ctx *ctx, const dx_pcie_response_t *r)
{
	struct dx_fast_state *s = ctx->fast;
	u32 i;

	for (i = 0; i < FAST_RP_RING; i++) {
		struct dx_fast_rp *e = &s->rp_done[i];

		if (!e->id || e->id != r->req_id)
			continue;
		if (e->status != r->status || e->inf_time != r->inf_time ||
		    e->argmax != r->argmax || e->proc_id != r->proc_id) {
			pr_warn("dx_fast: reply %u slot/ISR mismatch (status %d/%d, time %u/%u); slot polling off\n",
				r->req_id, e->status, r->status, e->inf_time, r->inf_time);
			s->rp_off = true;
			if ((r->status && !e->status) || e->proc_id != r->proc_id)
				s->failed = true;
		}
		e->id = 0;
		s->rp_pending--;
		return true;
	}
	return false;
}

/* Nothing is outstanding when a call starts: anything queued is the ISR
 * copy of a slot-read reply or stale, and a count without an entry is
 * reset so it cannot satisfy the next wait.
 */
static void fast_drain(struct dxrt_file_ctx *ctx)
{
	struct dxdev *d = ctx->dx;
	dx_pcie_response_t r;
	int ch;

	for (ch = 0; ch < DX_PCIE_RESP_NUM; ch++) {
		while (atomic_read(&d->response_pending[ch]) > 0) {
			if (dx_pcie_dequeue_response(d->id, ch, &r)) {
				atomic_dec_if_positive(&d->response_pending[ch]);
				break;
			}
			atomic_dec_if_positive(&d->response_pending[ch]);
			if (!fast_rp_take(ctx, &r))
				pr_warn_ratelimited("dx_fast: dropped stale reply %u on ch %d\n",
						    r.req_id, ch);
		}
	}
}

static bool fast_outstanding(const u32 *ids, u32 submitted, u32 id)
{
	u32 i;

	for (i = 0; id && i < submitted; i++)
		if (ids[i] == id)
			return true;
	return false;
}

static int fast_accept(struct dxrt_file_ctx *ctx, u32 *ids, u32 submitted,
		       const dx_pcie_response_t *r, int ch)
{
	u32 index;

	if (!r->req_id || r->proc_id != ctx->owner_tgid)
		return -EPROTO;
	for (index = 0; index < submitted; index++)
		if (ids[index] == r->req_id)
			break;
	if (index == submitted)
		return -EPROTO;
	/* Our id answered: it retires whatever else the reply says, so a bad
	 * channel or status fails this call without fencing the device. */
	ids[index] = 0;
	ctx->fast->job.retired++;
	if (r->dma_ch != ch || r->status || r->model_type || ctx->fast->failed ||
	    (unlikely(READ_ONCE(dx_fast_fault)) && cmpxchg(&dx_fast_fault, 1, 0) == 1))
		return -EPROTO;
	index += ctx->fast->job.result_base;
	ctx->fast->results[index] = (dxrt_response_t) {
		.req_id = r->req_id, .inf_time = r->inf_time, .argmax = r->argmax,
		.model_type = r->model_type, .status = r->status,
		.ppu_filter_num = r->ppu_filter_num, .proc_id = r->proc_id,
		.queue = r->queue, .dma_ch = r->dma_ch,
		.ddr_rd_bw = r->ddr_rd_bw, .ddr_wr_bw = r->ddr_wr_bw,
	};
	return 0;
}

/* An accepted job must retire even when the caller is interrupted. Stop
 * spinning on pressure or a fatal signal and use a bounded drain wait.
 * With @rpoll the spin also reads the response slot of a single request.
 */
static int fast_reap(struct dxrt_file_ctx *ctx, u32 *ids, u32 submitted, u32 spin_us,
		     bool rpoll, unsigned long deadline)
{
	struct dx_fast_state *s = ctx->fast;
	struct dxdev *d = ctx->dx;
	dx_pcie_response_t r = {};
	u64 end = ktime_get_ns() + (u64)spin_us * NSEC_PER_USEC;
	int ch, ret;

	rpoll = rpoll && s->mmio64 && !s->rp_off && submitted == 1 &&
		s->rp_seen[s->rp_ch] && s->rp_pending < FAST_RP_RING;
	for (;;) {
		while (spin_us && !fast_changed(ctx) && !need_resched() &&
		       !fatal_signal_pending(current) && ktime_get_ns() < end) {
			if (rpoll && dx_fast_resp_peek(ctx->binding, s->rp_ch, ids[0], &r) == 1 &&
			    r.proc_id == ctx->owner_tgid) {
				dx_ft_stamp(d->id, DX_FT_REAP_SEEN);
				/* The slot carried our replies before. The queue and
				 * channel words are not read on this path. */
				r.dma_ch = s->rp_ch;
				r.queue = s->rp_queue;
				/* Its ISR copy follows whether or not this is accepted. */
				fast_rp_remember(s, &r);
				return fast_accept(ctx, ids, submitted, &r, s->rp_ch);
			}
			cpu_relax();
		}
		/* Stale replies and late ISR copies never extend the deadline. */
		{
			long left = deadline - jiffies;

			if (left <= 0 || !wait_event_timeout(d->response_wq[0],
							    fast_changed(ctx), left))
				return -ETIMEDOUT;
		}
		if (!fast_alive(ctx))
			return -EIO;
		ch = fast_ready_channel(d);
		if (ch < 0)
			return -ENODATA;
		if (dx_pcie_dequeue_response(d->id, ch, &r)) {
			atomic_dec_if_positive(&d->response_pending[ch]);
			continue;
		}
		atomic_dec_if_positive(&d->response_pending[ch]);
		if (s->rp_pending && fast_rp_take(ctx, &r))
			continue;
		if (!fast_outstanding(ids, submitted, r.req_id) || r.proc_id != ctx->owner_tgid) {
			/* Not ours to judge: a reply from an earlier, abandoned call. */
			pr_warn_ratelimited("dx_fast: dropped stale reply %u on ch %d\n",
					    r.req_id, ch);
			continue;
		}
		dx_ft_stamp(d->id, DX_FT_REAP_SEEN);
		ret = fast_accept(ctx, ids, submitted, &r, ch);
		if (!ret && submitted == 1) {
			s->rp_seen[ch] = true;
			s->rp_ch = ch;
			s->rp_queue = r.queue;
		}
		return ret;
	}
}

static void fast_trace_begin(struct dxrt_file_ctx *ctx, u32 opts)
{
	int dev = ctx->dx->id;
	struct dx_fast_trace *t;

	if (!READ_ONCE(fast_trace) || dev >= DX_FT_DEVS)
		return;
	t = &dx_fast_tr[dev];
	memset(t->t, 0, sizeof(t->t));
	t->t[0] = DX_FT_MAGIC;
	t->t[DX_FT_ENTRY] = ktime_get_ns();
	t->t[DX_FT_CPU] = raw_smp_processor_id() + 1;
	t->t[DX_FT_OPTS] = opts;
	t->t[DX_FT_BAR_NS] = ctx->fast->bar_ns;
	smp_wmb();
	WRITE_ONCE(t->armed, true);
}

static void fast_trace_end(struct dxrt_file_ctx *ctx)
{
	int dev = ctx->dx->id;
	struct dx_fast_trace *t;

	if (!dx_ft_on(dev))
		return;
	t = &dx_fast_tr[dev];
	t->t[DX_FT_EXIT] = ktime_get_ns();
	WRITE_ONCE(t->armed, false);
	smp_wmb();
	memcpy((u8 *)ctx->fast->results + DX_FT_PAGE_OFFSET, t->t, sizeof(t->t));
}

static void fast_keep(struct dxrt_file_ctx *ctx, const struct dx_fast_xfer *x)
{
	if (x->unsafe) {
		ctx->fast->keep_window = true;
		ctx->fast->keep_seq = dx_fast_quiesce_seq(ctx->binding);
	}
}

static int fast_copy(struct dxrt_file_ctx *ctx, struct dx_fast_xfer *x, bool write)
{
	struct dx_fast_state *s = ctx->fast;
	const struct dx_fast_plan *p = s->job.plan;
	u64 va = write ? p->input_va : p->output_va;
	u32 len = write ? p->input_bytes : fast_read_bytes(p);
	size_t gap = write ? 0 : p->input_bytes;
	u64 ep = ctx->fast_info.mem_addr + p->input_offset + gap;
	int ret = -EAGAIN;

	if (va && (s->job.opts & FAST_OPT_PSG))
		ret = dx_fast_pdma_sg(ctx->binding, s->window, ctx, ep, va, len, write, x);
	else if (!va && (s->job.opts & FAST_OPT_PDMA))
		ret = dx_fast_pdma_start(ctx->binding, s->window, ep,
					 PAGE_SIZE + gap, len, write, x);
	if (ret == -EAGAIN)
		return dx_fast_transfer(ctx->binding, s->window, ctx, ep, va,
					PAGE_SIZE + gap, len, write, p->spin_us);
	if (ret || (write && (s->job.opts & FAST_OPT_OVERLAP)))
		return ret;
	return dx_fast_pdma_wait(ctx->binding, x, p->spin_us);
}

/* Fill only the three hardware slots. WAIT refills as replies retire, so
 * SUBMIT never blocks on a graph even for a 32-graph shared-input plan.
 */
static int fast_fill(struct dxrt_file_ctx *ctx, struct dx_fast_xfer *x)
{
	struct dx_fast_job *j = &ctx->fast->job;
	const struct dx_fast_plan *p = j->plan;
	u64 base = ctx->fast_info.mem_addr;

	while (j->submitted < p->count && j->submitted - j->retired < DX_PCIE_RESP_NUM) {
		const struct dx_fast_graph *g = &p->graph[j->submitted];
		dxrt_request_acc_t req = {
			.proc_id = ctx->owner_tgid, .dma_ch = j->submitted % DX_PCIE_RESP_NUM,
			/* The input range ends where this output starts. */
			.input = { .base = base, .offset = p->input_offset,
				   .size = j->offset - p->input_offset },
			.output = { .base = base, .offset = j->offset, .size = g->output_bytes },
			.model_cmds = g->commands, .cmd_offset = g->cmd_offset,
			.weight_offset = g->weight_offset,
		};
		bool posted = false;
		int ret;

		if (fatal_signal_pending(current) || atomic_read(&ctx->terminating))
			return -EINTR;
		req.req_id = atomic_inc_return(&ctx->dx->fast_serial);
		if (!req.req_id)
			req.req_id = atomic_inc_return(&ctx->dx->fast_serial);
		ret = fast_submit(ctx, &req, j->opts, x, p->spin_us, &posted);
		if (posted) {
			j->ids[j->submitted++] = req.req_id;
			j->offset += g->output_arena;
		}
		if (ret)
			return ret;
	}
	return 0;
}

/* ret != 0 means drain only. No new request, userspace lookup or D2H
 * during release. Keep the first error and bound the entire error drain.
 */
static int fast_finish(struct dxrt_file_ctx *ctx, int ret)
{
	struct dx_fast_state *s = ctx->fast;
	struct dx_fast_job *j = &s->job;
	const struct dx_fast_plan *p = j->plan;

	while (j->retired < j->submitted) {
		/* Three seconds per expected reply, success or error drain: a
		 * slow first reply must not eat the budget of the others. */
		unsigned long deadline = jiffies + msecs_to_jiffies(3000);
		u32 before = j->retired;
		int err;

		if (!fast_alive(ctx)) {
			ret = -EIO;
			break;
		}
		if (!ret && (fatal_signal_pending(current) || atomic_read(&ctx->terminating)))
			ret = -EINTR;
		err = fast_reap(ctx, j->ids, j->submitted, ret ? 0 : p->spin_us,
				j->opts & FAST_OPT_RPOLL, deadline);
		if (!ret)
			ret = err;
		if (before == j->retired) {
			/* No identified completion. A timed-out job may still be
			 * using device DRAM. Do not admit another user until recovery.
			 */
			fast_timeout(ctx);
			break;
		}
		if (!ret && j->submitted < p->count)
			ret = fast_fill(ctx, NULL);
	}
	if (!ret && (!fast_alive(ctx) || s->failed))
		ret = -EIO;
	if (!ret && (fatal_signal_pending(current) || atomic_read(&ctx->terminating)))
		ret = -EINTR;
	if (!ret && !(p->flags & DX_FAST_SKIP_OUT)) {
		struct dx_fast_xfer x = {};

		ret = fast_copy(ctx, &x, false);
		fast_keep(ctx, &x);
	}
	j->plan = NULL;
	fast_trace_end(ctx);
	if (ret)
		s->failed = true;
	else
		fast_ka_arm(s);
	return ret == -ERESTARTSYS ? -EINTR : ret;
}

void dxrt_fast_flush(struct dxrt_file_ctx *ctx)
{
	if (dxrt_fast_busy(ctx))
		fast_finish(ctx, -ECANCELED);
}

static int fast_execute(struct dxrt_file_ctx *ctx, const struct dx_fast_plan *p,
			u32 opts, bool async, u32 result_base)
{
	struct dx_fast_state *s = ctx->fast;
	struct dx_fast_xfer x = {};
	u8 mode = (opts & FAST_OPT_RESP) && s->mmio64 ? 2 : 1;
	int ret = 0;

	fast_trace_begin(ctx, opts);
	if (s->response_mode != mode) {
		dx_fast_responses(ctx->binding, mode);
		s->response_mode = mode;
	}
	/* Never drain at WAIT entry. A reply can beat SUBMIT back to user mode. */
	fast_drain(ctx);
	s->job.plan = p;
	s->job.opts = opts;
	s->job.offset = p->input_offset + p->input_bytes;
	s->job.result_base = result_base;
	s->job.submitted = s->job.retired = 0;
	if (s->failed || !fast_alive(ctx))
		ret = -EIO;
	else if (atomic_read(&ctx->terminating) || fatal_signal_pending(current))
		ret = -EINTR;
	else if (!(p->flags & DX_FAST_SKIP_IN))
		ret = fast_copy(ctx, &x, true);
	if (!ret)
		ret = fast_fill(ctx, &x);
	if (x.active) {
		/* Failed before reaching the locked queue. */
		int err = dx_fast_pdma_wait(ctx->binding, &x, 0);

		if (!ret)
			ret = err;
	}
	fast_keep(ctx, &x);
	if (!ret && async && fast_alive(ctx) && !atomic_read(&ctx->terminating) &&
	    !fatal_signal_pending(current))
		return 0;
	return fast_finish(ctx, ret);
}

static int fast_chain(struct dxrt_file_ctx *ctx, unsigned long arg)
{
	struct dx_fast_chain chain;
	const struct dx_fast_plan *plans[DX_FAST_CHAIN_MAX];
	u32 opts = READ_ONCE(fast_opt), i;
	u64 start, end;

	if (copy_from_user(&chain, (void __user *)arg, sizeof(chain)))
		return -EFAULT;
	if (chain.count < 2 || chain.count > DX_FAST_CHAIN_MAX)
		return -EINVAL;
	/* Validate the full chain before the first H2D. No implicit relocation
	 * or reinterpretation of padding between producer and consumer.
	 */
	for (i = 0; i < chain.count; i++) {
		const struct dx_fast_plan *p;
		u32 flags = (i ? DX_FAST_SKIP_IN : 0) |
			    (i + 1 < chain.count ? DX_FAST_SKIP_OUT : 0);

		if (chain.slots[i] >= DX_FAST_PLANS)
			return -EINVAL;
		p = ctx->fast->plans[chain.slots[i]];
		if (!p || p->count != 1 || p->flags != flags)
			return -EINVAL;
		if (i && ((u64)p->input_offset !=
			  (u64)plans[i - 1]->input_offset + plans[i - 1]->input_bytes ||
			  p->input_bytes != plans[i - 1]->graph[0].output_bytes))
			return -EINVAL;
		plans[i] = p;
	}
	start = plans[0]->input_offset;
	end = start;
	for (i = 0; i < chain.count; i++) {
		const struct dx_fast_plan *p = plans[i];

		end = max(end, (u64)p->input_offset + p->input_bytes + p->graph[0].output_arena);
	}
	for (i = 0; i < chain.count; i++) {
		const struct dx_fast_graph *g = &plans[i]->graph[0];

		if ((g->cmd_offset < end && g->cmd_offset + 960ULL * g->commands > start) ||
		    (g->weight_offset < end && (u64)g->weight_offset + g->weight_bytes > start))
			return -ERANGE;
	}
	for (i = 0; i < chain.count; i++) {
		int ret = fast_execute(ctx, plans[i], opts, false, i);

		if (ret)
			return ret;
	}
	return 0;
}

static long fast_command(struct dxrt_file_ctx *ctx, unsigned int cmd, unsigned long arg)
{
	struct dxdev *d = ctx->dx;
	struct dx_fast_state *s = ctx->fast;
	struct dx_fast_plan *p;
	int ret;

	static_assert(sizeof(struct dx_fast_caps) == 24);
	static_assert(sizeof(struct dx_fast_caps_v2) == 24);
	static_assert(sizeof(struct dx_fast_chain) == 36);
	static_assert(sizeof(struct dx_fast_plan) == 808);
	static_assert(sizeof(dxrt_response_t) == 40);
	static_assert(sizeof(dxrt_response_t) * DX_FAST_OPS <= DX_FT_PAGE_OFFSET);
	static_assert(DX_FT_PAGE_OFFSET + DX_FT_SLOTS * sizeof(u64) <= PAGE_SIZE);
	if (!current->mm || ctx->owner_tgid != current->tgid || atomic_read(&ctx->terminating))
		return -ECANCELED;
	if (cmd == DXRT_IOCTL_FAST_CAPS) {
		struct dx_fast_caps caps = { DX_FAST_VERSION, DX_FAST_OPS, DX_FAST_PLANS,
			DX_FAST_MAP_V3, DX_FAST_SPIN, ctx->fast_info.num_dma_ch };

		if (!ctx->fast_info.mem_size)
			return -EOPNOTSUPP;
		return copy_to_user((void __user *)arg, &caps, sizeof(caps)) ? -EFAULT : 0;
	}
	if (cmd == DXRT_IOCTL_FAST_CAPS_V2) {
		/* DX_FAST_SG is reported only while fast_opt enables it and
		 * dx_dma fast_sg_max_blocks allows at least one block. */
		u32 blocks = dx_fast_sg_blocks();
		struct dx_fast_caps_v2 ext = { DX_FAST_EXT_VERSION,
			DX_FAST_ASYNC | DX_FAST_CHAIN |
			((READ_ONCE(fast_opt) & FAST_OPT_PSG) && blocks ? DX_FAST_SG : 0),
			DX_FAST_MAP, DX_FAST_SG_BYTES, blocks, DX_FAST_CHAIN_MAX };

		if (!ctx->fast_info.mem_size)
			return -EOPNOTSUPP;
		return copy_to_user((void __user *)arg, &ext, sizeof(ext)) ? -EFAULT : 0;
	}
	if (!s || s->failed || dxrt_dev_state_errno(d) || atomic_read(&d->recovering) ||
	    s->epoch != atomic_read(&d->recovery_epoch))
		return -EIO;
	if (cmd == DXRT_IOCTL_EXEC_WAIT) {
		if (!s->job.plan || arg != s->job.plan->slot)
			return -EINVAL;
		return fast_finish(ctx, 0);
	}
	if (s->job.plan)
		return -EBUSY;
	if (cmd == DXRT_IOCTL_EXEC_CHAIN)
		return fast_chain(ctx, arg);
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
	    (cmd != DXRT_IOCTL_EXEC_SUBMIT &&
	     (cmd == DXRT_IOCTL_EXEC_BATCH) != (p->count > 1)))
		return -EINVAL;
	return fast_execute(ctx, p, READ_ONCE(fast_opt), cmd == DXRT_IOCTL_EXEC_SUBMIT, 0);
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
