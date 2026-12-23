// SPDX-License-Identifier: GPL-2.0-only
// Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc.

#include <linux/sched/signal.h>
#include "dx_fast_trace.h"

struct dx_fast_trace dx_fast_tr[DX_FT_DEVS];
EXPORT_SYMBOL_GPL(dx_fast_tr);

/* Test hook (one shot): abandon the next polled block (1) or the next
 * device-to-host block (2) right after its doorbell, so
 * dx_fast_pdma_wait() stops a live transfer. */
static uint fast_dma_fault;
module_param(fast_dma_fault, uint, 0644);
MODULE_PARM_DESC(fast_dma_fault, "Test only: abort the next polled DMA block (1) or D2H block (2)");

static uint fast_sg_max_blocks = 32;
module_param(fast_sg_max_blocks, uint, 0644);
MODULE_PARM_DESC(fast_sg_max_blocks, "Max coalesced SG blocks for polled eDMA before dmaengine fallback");

/* Effective polled SG block limit, as FAST_CAPS_V2 reports it. */
u32 dx_fast_sg_blocks(void)
{
	return min_t(u32, READ_ONCE(fast_sg_max_blocks), DX_FAST_SG_BLOCKS);
}
EXPORT_SYMBOL_GPL(dx_fast_sg_blocks);

/* Upper bound of one polled SG block, merged or split. Each block is one
 * doorbell with a deadline check between blocks. */
#define DX_FAST_SG_SEG		(1U << 20)

/* The RT file owns this window. File-backed VMAs retain the file reference.
 * Never rediscover a device by minor when dropping a detached window.
 */
struct dx_fast_block {
	dma_addr_t host;
	u32 len;
};

struct dx_fast_window {
	struct device *dev;
	void *cpu;
	dma_addr_t dma;
	size_t bytes;
	/* Retired with a transfer that could not be stopped. */
	struct list_head held;
	long held_seq;
	int idx;
	struct scatterlist sg;
	/* Scratch space under fast_gate, never mapped to userspace. */
	struct dx_fast_block blocks[DX_FAST_SG_BLOCKS];
};

void dx_fast_window_free(struct dx_fast_window *w)
{
	if (!w)
		return;
	if (w->cpu)
		dma_free_coherent(w->dev, w->bytes, w->cpu, w->dma);
	put_device(w->dev);
	kvfree(w);
}
EXPORT_SYMBOL_GPL(dx_fast_window_free);

static LIST_HEAD(dx_fast_held);
static DEFINE_SPINLOCK(dx_fast_held_lock);

/* Reset attempt count. Read it after a stop failed and pass it back with
 * the memory that the failed transfer may still target. */
long dx_fast_quiesce_seq(struct dw_edma *dw)
{
	smp_mb();	/* read after the failed stop, never before */
	return atomic_long_read(&dw->fast_qs_started);
}
EXPORT_SYMBOL_GPL(dx_fast_quiesce_seq);

/* Drop a session window. One whose transfer could not be stopped (@unsafe,
 * with @seq from dx_fast_quiesce_seq() after that failure) is freed only
 * once a reset numbered above @seq has quiesced the engine; until then it
 * stays on a held list instead of leaking until module unload.
 */
void dx_fast_window_retire(struct dw_edma *dw, struct dx_fast_window *w,
			   bool unsafe, long seq)
{
	if (!w)
		return;
	if (unsafe && atomic_long_read(&dw->fast_qs_done) <= seq) {
		w->held_seq = seq;
		spin_lock(&dx_fast_held_lock);
		/* Recheck under the lock: dx_fast_quiesced() publishes first. */
		if (atomic_long_read(&dw->fast_qs_done) <= seq) {
			list_add_tail(&w->held, &dx_fast_held);
			spin_unlock(&dx_fast_held_lock);
			pr_warn("dx_fast: dev %d holding a %zu-byte DMA window until the next channel reset\n",
				w->idx, w->bytes);
			return;
		}
		spin_unlock(&dx_fast_held_lock);
	}
	dx_fast_window_free(w);
}
EXPORT_SYMBOL_GPL(dx_fast_window_retire);

/* Reset attempt @seq saw every channel idle or reset the endpoint, with
 * dev_state not LIVE (or no channel allocated), so no polled transfer
 * started since. Free what was abandoned before the attempt began.
 * Callers hold dw->wr_lock, or pass @seq == LONG_MAX from PCI remove
 * after the engine was quiesced and bus mastering stopped.
 */
void dx_fast_quiesced(struct dw_edma *dw, long seq)
{
	struct dx_fast_window *w, *tmp;
	unsigned int freed = 0;
	LIST_HEAD(doomed);

	spin_lock(&dx_fast_held_lock);
	if (atomic_long_read(&dw->fast_qs_done) < seq)
		atomic_long_set(&dw->fast_qs_done, seq);
	list_for_each_entry_safe(w, tmp, &dx_fast_held, held) {
		if (w->idx == dw->idx && w->held_seq < seq)
			list_move_tail(&w->held, &doomed);
	}
	spin_unlock(&dx_fast_held_lock);
	list_for_each_entry_safe(w, tmp, &doomed, held) {
		list_del(&w->held);
		dx_fast_window_free(w);
		freed++;
	}
	if (freed)
		pr_info("dx_fast: dev %d freed %u held DMA windows after reset\n",
			dw->idx, freed);
	if (seq != LONG_MAX)
		dx_buf_registry_reap_quarantined(dw->idx, seq);
}

struct dx_fast_window *dx_fast_window_map(struct dw_edma *dw,
					  struct vm_area_struct *vma, void **cpu)
{
	struct device *dev = dx_sgdma_dma_device(dw, true);
	struct dx_fast_window *w;
	size_t size = vma->vm_end - vma->vm_start;
	int ret;

	if (!dev || dev != dx_sgdma_dma_device(dw, false) || !dma_can_mmap(dev))
		return ERR_PTR(-EOPNOTSUPP);
	if (vma->vm_pgoff || !size || size > DX_FAST_MAP ||
	    !(vma->vm_flags & VM_SHARED) || (vma->vm_flags & VM_EXEC))
		return ERR_PTR(-EINVAL);
	w = kvzalloc(sizeof(*w), GFP_KERNEL);
	if (!w)
		return ERR_PTR(-ENOMEM);
	w->dev = get_device(dev);
	w->bytes = size;
	w->idx = dw->idx;
	INIT_LIST_HEAD(&w->held);
	/* Above the ABI 3 size, fail fast instead of compacting for an
	 * order-10 block; userspace retries with a smaller window. */
	w->cpu = dma_alloc_coherent(dev, size, &w->dma, GFP_KERNEL | __GFP_NOWARN |
				    (size > DX_FAST_MAP_V3 ? __GFP_NORETRY : 0));
	if (!w->cpu) {
		dx_fast_window_free(w);
		return ERR_PTR(-ENOMEM);
	}
	memset(w->cpu, 0, size);
	sg_init_table(&w->sg, 1);
	vm_flags_clear(vma, VM_MAYEXEC);
	vm_flags_set(vma, VM_DONTEXPAND | VM_DONTDUMP | VM_DONTCOPY);
	ret = dma_mmap_coherent(dev, vma, w->cpu, w->dma, size);
	if (ret) {
		dx_fast_window_free(w);
		return ERR_PTR(ret);
	}
	*cpu = w->cpu;
	return w;
}
EXPORT_SYMBOL_GPL(dx_fast_window_map);

/* Called synchronously under the per-file write lock and a live
 * PCI binding. The eDMA engine consumes only sg_dma_address/sg_dma_len.
 */
int dx_fast_transfer(struct dw_edma *dw, struct dx_fast_window *w, void *owner,
		     u64 ep, u64 va, size_t offset, u32 len, bool write, u32 spin_us)
{
	struct dma_chan *chan = write ? dw->rd_dma_chan[0] : dw->wr_dma_chan[0];
	struct dx_dma_io_cb cb = {
		.len = len, .ep_addr = ep, .write = write, .is_llm = true,
		.dma_ch_id = write ? dw->wr_dma_id : dw->rd_dma_id,
		.pre_mapped = true, .fast = true, .spin_us = spin_us,
	};
	int ret;

	if (!dx_pcie_ready(dw) || !chan || !chan->device ||
	    chan->device->dev != w->dev || !len)
		return -ENODEV;
	if (va) {
		ret = dx_buf_borrow_owned(dw->idx, va, len, write, owner,
					  &cb.sgt, &cb.reg);
		if (ret)
			return ret;
		cb.registered = true;
	} else {
		if (offset < PAGE_SIZE || offset > w->bytes || len > w->bytes - offset)
			return -ERANGE;
		sg_dma_address(&w->sg) = w->dma + offset;
		sg_dma_len(&w->sg) = len;
		cb.sgt.sgl = &w->sg;
		cb.sgt.nents = cb.sgt.orig_nents = 1;
	}
	dma_wmb();
	ret = dw_edma_run(&cb, chan, dw->idx, write ? 0 : 1);
	dma_rmb();
	if (cb.registered)
		dx_buf_registry_release(cb.reg);
	return ret < 0 ? ret : (ret || cb.result ? -EIO : 0);
}
EXPORT_SYMBOL_GPL(dx_fast_transfer);

/*
 * Polled transfer on channel zero (fast_opt bit 2). Bypasses
 * dmaengine: no descriptor allocation, no completion MSI, no ISR status
 * reads and no tasklet. The run lock and channel ownership of
 * dw_edma_run() exclude dmaengine users of the same channel until
 * dx_fast_pdma_wait() returns; a busy, failed or unidle channel is
 * refused with -EAGAIN and the caller falls back to dmaengine.
 */
static void dx_fast_ring(struct dx_fast_xfer *x, dma_addr_t host, u32 len)
{
	if (x->write)
		dw_edma_v0_core_fast_start(x->chan, host, x->ep, len);
	else
		dw_edma_v0_core_fast_start(x->chan, x->ep, host, len);
	x->ep += len;
}

static int dx_fast_start(struct dw_edma *dw, struct dx_fast_window *w,
			 u64 ep, dma_addr_t host, u32 len, bool write, struct dx_fast_xfer *x)
{
	struct dma_chan *dchan = write ? dw->rd_dma_chan[0] : dw->wr_dma_chan[0];
	int run = write ? 0 : 1;
	struct dw_edma_chan *chan;
	struct dma_chan_lock *lock;
	unsigned long flags, vflags;
	bool busy;
	u32 cs;

	x->active = false;
	if (!dx_pcie_ready(dw) || !dchan || !dchan->device ||
	    dchan->device->dev != w->dev || !len)
		return -ENODEV;
	chan = dchan2dw_edma_chan(dchan);
	if (chan->dir == EDMA_DIR_READ ? chan->id >= EDMA_MAX_RD_CH : chan->id >= EDMA_MAX_WR_CH)
		return -EINVAL;
	if (!dw_edma_run_trylock(dw->idx, run))
		return -EAGAIN;
	lock = chan->dir == EDMA_DIR_READ ? &dw->rd_dma_chan_locks[chan->id] :
					    &dw->wr_dma_chan_locks[chan->id];
	if (!dx_dma_try_acquire_chan_ownership(lock, &flags)) {
		dw_edma_run_unlock(dw->idx, run);
		return -EAGAIN;
	}
	spin_lock_irqsave(&chan->vc.lock, vflags);
	busy = READ_ONCE(chan->xfer_started) || chan->status != EDMA_ST_IDLE ||
	       READ_ONCE(chan->hw_err) || atomic_read(&dw->dev_state) != DX_DEV_LIVE;
	spin_unlock_irqrestore(&chan->vc.lock, vflags);
	/* After a failure or a dmaengine transfer, start only from CS 0 or 3. */
	if (!busy && READ_ONCE(chan->fast_dirty)) {
		busy = dw_edma_v0_core_ch_status_checked(chan, &cs) || (cs != 0 && cs != 3);
		if (!busy)
			WRITE_ONCE(chan->fast_dirty, false);
	}
	if (busy) {
		dx_dma_release_chan_ownership(lock, &flags);
		dw_edma_run_unlock(dw->idx, run);
		return -EAGAIN;
	}
	x->ep = ep;
	x->chan = chan;
	x->lock = lock;
	x->run = run;
	x->epoch = atomic_read(&dw->recovery_epoch);
	x->write = write;
	x->active = true;
	WRITE_ONCE(chan->fast_polling, true);
	dx_ft_xfer(dw->idx, write, DX_FT_PREP);
	if (x->reg) {
		enum dma_data_direction dir = write ? DMA_TO_DEVICE : DMA_FROM_DEVICE;

		dma_sync_sg_for_device(w->dev, x->sgl, x->orig_nents, dir);
		/* A streaming sync may walk thousands of pages. Do not ring
		 * a doorbell across a reset or unplug during that interval.
		 */
		if (atomic_read(&dw->recovery_epoch) != x->epoch ||
		    READ_ONCE(chan->hw_err) || !dx_pcie_ready(dw)) {
			dma_sync_sg_for_cpu(w->dev, x->sgl, x->orig_nents, dir);
			WRITE_ONCE(chan->fast_dirty, true);
			WRITE_ONCE(chan->fast_polling, false);
			x->active = false;
			dx_dma_release_chan_ownership(lock, &flags);
			dw_edma_run_unlock(dw->idx, run);
			return -EIO;
		}
	}
	dma_wmb();
	dx_ft_set(dw->idx, write ? DX_FT_H2D_BLOCKS : DX_FT_D2H_BLOCKS, x->remaining + 1);
	dx_ft_xfer(dw->idx, write, DX_FT_BELL);
	dx_fast_ring(x, host, len);
	return 0;
}

int dx_fast_pdma_start(struct dw_edma *dw, struct dx_fast_window *w, u64 ep,
		       size_t offset, u32 len, bool write, struct dx_fast_xfer *x)
{
	if (offset < PAGE_SIZE || offset > w->bytes || len > w->bytes - offset)
		return -ERANGE;
	*x = (struct dx_fast_xfer) {};
	return dx_fast_start(dw, w, ep, w->dma + offset, len, write, x);
}
EXPORT_SYMBOL_GPL(dx_fast_pdma_start);

static int dx_fast_progress(struct dw_edma *dw, struct dx_fast_xfer *x,
			    u32 spin_us, bool leave_last);

/* Preflight the entire mapped list before issuing the first doorbell.
 * Direct mappings can have one entry per page. Join adjacent DMA addresses
 * within the device limits, leaving the original streaming mapping intact.
 * Only this setup phase can request dmaengine fallback.
 */
int dx_fast_pdma_sg(struct dw_edma *dw, struct dx_fast_window *w, void *owner,
		    u64 ep, u64 va, u32 len, bool write, struct dx_fast_xfer *x)
{
	const u64 boundary = dma_get_seg_boundary(w->dev);
	const u32 max_seg = min_t(u32, dma_get_max_seg_size(w->dev), DX_FAST_SG_SEG);
	const u32 block_cap = min_t(u32, READ_ONCE(fast_sg_max_blocks), DX_FAST_SG_BLOCKS);
	struct dx_fast_block *block = NULL;
	struct sg_table table;
	struct scatterlist *sg;
	u32 i, n = 0, left = len;
	int ret;

	*x = (struct dx_fast_xfer) {};
	if (!block_cap || len > DX_FAST_SG_BYTES)
		return -EAGAIN;
	ret = dx_buf_borrow_owned(dw->idx, va, len, write, owner, &table, &x->reg);
	if (ret)
		return ret;
	ret = -EIO;
	for_each_sg(table.sgl, sg, table.nents, i) {
		dma_addr_t addr = sg_dma_address(sg);
		u32 bytes = sg_dma_len(sg);

		if (!bytes || bytes > left || addr > U64_MAX - bytes)
			goto put;
		left -= bytes;
		while (bytes) {
			u32 piece;

			if (block && block->host + block->len == addr &&
			    block->len < max_seg) {
				piece = min(bytes, max_seg - block->len);
				if (!((block->host ^ (addr + piece - 1)) & ~boundary)) {
					block->len += piece;
					addr += piece;
					bytes -= piece;
					continue;
				}
			}
			if (n == block_cap) {
				ret = -EAGAIN;
				goto put;
			}
			/* A mapped entry already respects the boundary; split
			 * one larger than a block at block size. */
			piece = min(bytes, max_seg);
			block = &w->blocks[n++];
			block->host = addr;
			block->len = piece;
			addr += piece;
			bytes -= piece;
		}
	}
	if (left || !n)
		goto put;
	x->sgl = table.sgl;
	x->orig_nents = table.orig_nents;
	x->remaining = n - 1;
	x->next = w->blocks + 1;
	ret = dx_fast_start(dw, w, ep, w->blocks[0].host, w->blocks[0].len, write, x);
	if (!ret) {
		/* Only overlap the final block with the firmware queue lock.
		 * No queue lock across a fragmented multi-megabyte copy.
		 */
		if (write && x->remaining)
			return dx_fast_progress(dw, x, 0, true);
		return 0;
	}
put:
	dx_buf_registry_release(x->reg);
	x->reg = NULL;
	return ret;
}
EXPORT_SYMBOL_GPL(dx_fast_pdma_sg);

/*
 * Ownership is released only once the block can no longer write host
 * memory: completed, stopped by STOP doorbell or engine reset, or killed by
 * recovery (epoch change, hw_err, dead link). If the channel cannot be
 * stopped, x->unsafe tells the caller to keep the window allocated.
 */
static int dx_fast_progress(struct dw_edma *dw, struct dx_fast_xfer *x,
			    u32 spin_us, bool leave_last)
{
	struct dw_edma_chan *chan = x->chan;
	u64 start = ktime_get_ns(), now;
	u64 spin_end = start + (u64)max(spin_us, 100U) * NSEC_PER_USEC;
	u64 deadline = x->deadline ? x->deadline : start + 500ULL * NSEC_PER_MSEC;
	unsigned long flags;
	u32 polls = 0;
	int ret;

	if (!x->active)
		return -EINVAL;
	if (unlikely(READ_ONCE(fast_dma_fault)) &&
	    ((!x->write && cmpxchg(&fast_dma_fault, 2, 0) == 2) ||
	     cmpxchg(&fast_dma_fault, 1, 0) == 1)) {
		pr_info("dx_fast: fast_dma_fault: abandoning a live %s block\n",
			x->write ? "H2D" : "D2H");
		ret = -ETIMEDOUT;
		goto failed;
	}
	for (;;) {
		if (atomic_read(&dw->recovery_epoch) != x->epoch ||
		    READ_ONCE(chan->hw_err) || !dx_pcie_ready(dw)) {
			ret = -ECANCELED;	/* recovery owns the channel */
			break;
		}
		polls++;
		ret = dw_edma_v0_core_fast_poll(chan);
		if (ret == 1 && x->remaining) {
			struct dx_fast_block *block = x->next++;

			/* One deadline for the whole list. Never replay a prefix. */
			dw_edma_v0_core_fast_clear(chan);
			now = ktime_get_ns();
			if (now >= deadline || fatal_signal_pending(current)) {
				ret = now >= deadline ? -ETIMEDOUT : -EINTR;
				break;
			}
			if (need_resched())
				cond_resched();
			if (atomic_read(&dw->recovery_epoch) != x->epoch ||
			    READ_ONCE(chan->hw_err) || !dx_pcie_ready(dw)) {
				ret = -ECANCELED;
				break;
			}
			x->remaining--;
			dx_fast_ring(x, block->host, block->len);
			if (leave_last && !x->remaining) {
				if (dx_ft_on(dw->idx))
					dx_fast_tr[dw->idx].t[DX_FT_POLLS] += polls;
				x->deadline = deadline;
				return 0;
			}
			spin_end = now + 100 * NSEC_PER_USEC;
			continue;
		}
		if (ret)
			break;
		now = ktime_get_ns();
		if (now > deadline) {
			ret = -ETIMEDOUT;
			break;
		}
		if (now < spin_end && !need_resched())
			cpu_relax();
		else
			usleep_range(5, 20);
	}
failed:
	dx_ft_xfer(dw->idx, x->write, DX_FT_SEEN);
	if (dx_ft_on(dw->idx))
		dx_fast_tr[dw->idx].t[DX_FT_POLLS] += polls;
	if (ret == 1) {
		dw_edma_v0_core_fast_clear(chan);
		ret = 0;
	} else {
		if (ret == -ENODEV || ret == -ECANCELED) {
			/* Link teardown may still be stopping bus mastering. */
			x->unsafe = true;
		} else if (ret == -ETIMEDOUT || ret == -EIO) {
			/* Still ours: stop it before anyone reuses the window. */
			bool idle = dw_edma_v0_core_fast_abort(chan);

			dw_edma_v0_core_fast_clear(chan);
			if (!idle) {
				x->unsafe = true;
#if IS_ENABLED(CONFIG_DX_AI_ACCEL_RT)
				dx_pcie_enqueue_event_response(dw->idx,
							       ERR_PCIE_DMA_CH_FAIL(chan->id));
#endif
			}
		}
		WRITE_ONCE(chan->fast_dirty, true);
		pr_err_ratelimited("dx_fast: polled %s transfer failed (%d) after %u polls%s\n",
				   x->write ? "H2D" : "D2H", ret, polls,
				   x->unsafe ? ", channel not stopped" : "");
		if (ret == -ECANCELED)
			ret = -EIO;
	}
	dma_rmb();
	if (x->reg) {
		if (x->unsafe) {
			dx_buf_quarantine(x->reg, dx_fast_quiesce_seq(dw));
			x->unsafe = false; /* the coherent window was never targeted */
		} else {
			dma_sync_sg_for_cpu(chan->chip->dev, x->sgl, x->orig_nents,
					    x->write ? DMA_TO_DEVICE : DMA_FROM_DEVICE);
			dx_buf_registry_release(x->reg);
		}
		x->reg = NULL;
	}
	WRITE_ONCE(chan->fast_polling, false);
	x->active = false;
	dx_dma_release_chan_ownership(x->lock, &flags);
	dw_edma_run_unlock(dw->idx, x->run);
	dx_ft_xfer(dw->idx, x->write, DX_FT_XEXIT);
	return ret;
}

int dx_fast_pdma_wait(struct dw_edma *dw, struct dx_fast_xfer *x, u32 spin_us)
{
	return dx_fast_progress(dw, x, spin_us, false);
}
EXPORT_SYMBOL_GPL(dx_fast_pdma_wait);
