// SPDX-License-Identifier: GPL-2.0-only
// Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc.

/* The RT file owns this window. File-backed VMAs retain the file reference.
 * Never rediscover a device by minor when dropping a detached window.
 */
struct dx_fast_window {
	struct device *dev;
	void *cpu;
	dma_addr_t dma;
	size_t bytes;
	struct scatterlist sg;
};

void dx_fast_window_free(struct dx_fast_window *w)
{
	if (!w)
		return;
	if (w->cpu)
		dma_free_coherent(w->dev, w->bytes, w->cpu, w->dma);
	put_device(w->dev);
	kfree(w);
}
EXPORT_SYMBOL_GPL(dx_fast_window_free);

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
	w = kzalloc(sizeof(*w), GFP_KERNEL);
	if (!w)
		return ERR_PTR(-ENOMEM);
	w->dev = get_device(dev);
	w->bytes = size;
	w->cpu = dma_alloc_coherent(dev, size, &w->dma, GFP_KERNEL | __GFP_NOWARN);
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
