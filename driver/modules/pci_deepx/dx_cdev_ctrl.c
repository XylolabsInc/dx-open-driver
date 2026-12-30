// SPDX-License-Identifier: GPL-2.0
// Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc.
// Modified 2026-12-14 for DX-M1 PCIe and runtime support.
/*
 * Derived from the Xilinx DMA IP Core driver for Linux (XDMA):
 * Copyright (c) 2016-present, Xilinx, Inc. All rights reserved.
 *
 * Modifications Copyright (c) 2022-2023 DeepX, Inc. and/or its affiliates.
 * DeepX eDMA PCIe driver
 *
 * Author: Taegyun An <atg@deepx.ai>
 */
#include <linux/fs.h>

#include "dx_cdev_ctrl.h"
#include "dw-edma-core.h"
#include "dx_lib.h"
#include "version.h"
#include "dx_util.h"
#include "dx_pcie_api.h"

#if ACCESS_OK_2_ARGS
#define xlx_access_ok(X, Y, Z) access_ok(Y, Z)
#else
#define xlx_access_ok(X, Y, Z) access_ok(X, Y, Z)
#endif

static void __iomem *xcdev_get_match_bar_addr(struct dx_dma_cdev *xcdev, loff_t pos)
{
	struct dw_edma *dw = xcdev->xpdev->dw;
	void __iomem *bar_addr = NULL;
	int i;

	for (i = 0; i < dw->user_bar_cnt; i++) {
		if (xcdev->bar == dw->npu_region[i].bar_num) {
			if (pos < 0 || (u64)pos + sizeof(u32) > dw->npu_region[i].sz)
				return NULL;
			bar_addr = dw->npu_region[i].vaddr + pos;
			break;
		}
	}
	return bar_addr;
}
/*
 * character device file operations for control bus (through control bridge)
 */
static ssize_t char_ctrl_read(struct file *fp, char __user *buf, size_t count,
		loff_t *pos)
{
	struct dx_dma_cdev *xcdev = (struct dx_dma_cdev *)fp->private_data;
	struct dw_edma *dw __free(dx_pcie_io) = dx_cdev_begin(xcdev);
	void __iomem *reg;
	u32 w;
	int rv;

	if (!dw || !dx_pcie_ready(dw))
		return -ENODEV;
	rv = dx_cdev_check(__func__, xcdev, 0);
	if (rv < 0)
		return rv;

	/* only 32-bit aligned and 32-bit multiples */
	if (count < sizeof(w) || (*pos & 3))
		return -EPROTO;
	/* first address is BAR base plus file position offset */
	reg = xcdev_get_match_bar_addr(xcdev, *pos);
	if (!reg)
		return -EBADSLT;

	//w = read_register(reg);
	w = ioread32(reg);
	dbg_sg("%s(@%p, count=%ld, pos=%d) value = 0x%08x\n",
			__func__, reg, (long)count, (int)*pos, w);
	rv = copy_to_user(buf, &w, 4);
	if (rv)
		return -EFAULT;

	*pos += 4;
	return 4;
}

static ssize_t char_ctrl_write(struct file *file, const char __user *buf,
			size_t count, loff_t *pos)
{
	struct dx_dma_cdev *xcdev = (struct dx_dma_cdev *)file->private_data;
	struct dw_edma *dw __free(dx_pcie_io) = dx_cdev_begin(xcdev);
	void __iomem *reg;
	u32 w;
	int rv;

	if (!dw || !dx_pcie_ready(dw))
		return -ENODEV;
	rv = dx_cdev_check(__func__, xcdev, 0);
	if (rv < 0)
		return rv;

	/* only 32-bit aligned and 32-bit multiples */
	if (count < sizeof(w) || (*pos & 3))
		return -EPROTO;

	/* first address is BAR base plus file position offset */
	reg = xcdev_get_match_bar_addr(xcdev, *pos);
	if (!reg)
		return -EBADSLT;

	rv = copy_from_user(&w, buf, 4);
	if (rv)
		return -EFAULT;
	if (!dx_pcie_ready(dw))
		return -ENODEV;

	dbg_sg("%s(0x%08x @%p, count=%ld, pos=%d)\n",
			__func__, w, reg, (long)count, (int)*pos);
	//write_register(w, reg);
	iowrite32(w, reg);
	*pos += 4;
	return 4;
}

static long version_ioctl(struct dx_dma_cdev *xcdev, void __user *arg)
{
	struct dx_dma_ioc_info obj;
	struct dx_dma_pci_dev *xpdev = xcdev->xpdev;
	struct dw_edma *dw = xcdev->xpdev->dw;
	int rv;

	rv = copy_from_user((void *)&obj, arg, sizeof(struct dx_dma_ioc_info));
	if (rv) {
		pr_info("copy from user failed %d/%ld.\n",
			rv, sizeof(struct dx_dma_ioc_info));
		return -EFAULT;
	}
	memset(&obj, 0, sizeof(obj));
	obj.vendor = xpdev->pdev->vendor;
	obj.device = xpdev->pdev->device;
	obj.subsystem_vendor = xpdev->pdev->subsystem_vendor;
	obj.subsystem_device = xpdev->pdev->subsystem_device;
	obj.feature_id = dw->idx;
	obj.driver_version = DRV_MOD_VERSION_NUMBER;
	obj.domain = 0;
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(5, 2, 0))
	obj.bus = PCI_BUS_NUM(pci_dev_id(xpdev->pdev));
	obj.dev = PCI_SLOT(pci_dev_id(xpdev->pdev));
	obj.func = PCI_FUNC(pci_dev_id(xpdev->pdev));
#else
	obj.bus = PCI_BUS_NUM(xpdev->pdev->devfn);
	obj.dev = PCI_SLOT(xpdev->pdev->devfn);
	obj.func = PCI_FUNC(xpdev->pdev->devfn);
#endif
	dbg_sg("vendor             : 0x%x\n",   obj.vendor);
	dbg_sg("device             : 0x%x\n",   obj.device);
	dbg_sg("subsystem_vendor   : 0x%x\n",   obj.subsystem_vendor);
	dbg_sg("subsystem_device   : 0x%x\n",   obj.subsystem_device);
	dbg_sg("dma_engine_version : 0x%x\n",   obj.dma_engine_version);
	dbg_sg("driver_version     : %d\n",     obj.driver_version);
	dbg_sg("feature_id         : 0x%llx\n", obj.feature_id);
	dbg_sg("domain             : 0x%x\n",   obj.domain);
	dbg_sg("bus                : 0x%x\n",   obj.bus);
	dbg_sg("dev                : 0x%x\n",   obj.dev);
	dbg_sg("func               : 0x%x\n",   obj.func);

	if (copy_to_user(arg, &obj, sizeof(struct dx_dma_ioc_info)))
		return -EFAULT;
	return 0;
}

static int dx_get_current_spd(struct dw_edma *dw)
{
	struct pci_dev *pci_dev = dw->pdev;
	u16 linkstat;
	if (pcie_capability_read_word(pci_dev, PCI_EXP_LNKSTA, &linkstat))
		return -EINVAL;
	return linkstat & PCI_EXP_LNKSTA_CLS;
}

static int dx_get_current_width(struct dw_edma *dw)
{
	struct pci_dev *pci_dev = dw->pdev;
	u16 linkstat;
	if (pcie_capability_read_word(pci_dev, PCI_EXP_LNKSTA, &linkstat))
		return -EINVAL;
	return (linkstat & PCI_EXP_LNKSTA_NLW) >> PCI_EXP_LNKSTA_NLW_SHIFT;
}

void dx_pcie_get_driver_info(struct deepx_pcie_info *info, int dev_id)
{
	struct dw_edma *dw = dx_dev_list_get(dev_id);
	/* Callers copy the whole struct out, padding included. */
	memset(info, 0, sizeof(*info));

	info->driver_version = DRV_MOD_VERSION_NUMBER;
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(5, 2, 0))
	info->bus = PCI_BUS_NUM(pci_dev_id(dw->pdev));
	info->dev = PCI_SLOT(pci_dev_id(dw->pdev));
	info->func = PCI_FUNC(pci_dev_id(dw->pdev));
#else
	info->bus = PCI_BUS_NUM(dw->pdev->devfn);
	info->dev = PCI_SLOT(dw->pdev->devfn);
	info->func = PCI_FUNC(dw->pdev->devfn);
#endif
	info->speed = dx_get_current_spd(dw);
	info->width = dx_get_current_width(dw);
}
EXPORT_SYMBOL_GPL(dx_pcie_get_driver_info);

static long perf_get_ioctl(struct dx_dma_cdev *xcdev, void __user *arg)
{
	struct dx_dma_ioc_perf obj;
	dx_pcie_profiler_t *p;
	int i;

	if (copy_from_user(&obj, arg, sizeof(obj)))
		return -EFAULT;

	if (obj.dev_id >= 16 || obj.dma_id >= 4 || obj.direction >= 2)
		return -EINVAL;

	p = g_pcie_prof[obj.dev_id][obj.dma_id][obj.direction];

	for (i = 0; i < DX_DMA_PERF_MAX_PHASES && i < PCIE_PERF_MAX_T; i++)
		obj.phase_avg_ns[i] = p[i].perf_avg_t;

	obj.count = p[PCIE_DMA_XFER_T].count;
	obj.size = p[PCIE_DMA_XFER_T].size;

	if (copy_to_user(arg, &obj, sizeof(obj)))
		return -EFAULT;

	return 0;
}

static long char_ctrl_ioctl(struct file *filp, unsigned int cmd, unsigned long arg)
{
	struct dx_dma_cdev *xcdev = (struct dx_dma_cdev *)filp->private_data;
	struct dw_edma *dw __free(dx_pcie_io) = dx_cdev_begin(xcdev);
	struct dx_dma_ioc_base ioctl_obj;
	long result = 0;
	int rv;

	if (!dw || !dx_pcie_ready(dw))
		return -ENODEV;
	rv = dx_cdev_check(__func__, xcdev, 0);
	if (rv < 0)
		return rv;

	dbg_sg("cmd 0x%x, dw 0x%p, pdev 0x%p.\n", cmd, dw, dw->pdev);

	if (_IOC_TYPE(cmd) != DX_DMA_IOC_MAGIC) {
		pr_err("cmd %u, bad magic 0x%x/0x%x.\n",
			 cmd, _IOC_TYPE(cmd), DX_DMA_IOC_MAGIC);
		return -ENOTTY;
	}

	if (_IOC_DIR(cmd) & _IOC_READ)
		result = !xlx_access_ok(VERIFY_WRITE, (void __user *)arg,
				_IOC_SIZE(cmd));
	else if (_IOC_DIR(cmd) & _IOC_WRITE)
		result =  !xlx_access_ok(VERIFY_READ, (void __user *)arg,
				_IOC_SIZE(cmd));

	if (result) {
		pr_err("bad access %ld.\n", result);
		return -EFAULT;
	}

	switch (cmd) {
	case DX_DMA_IOCINFO:
		if (copy_from_user((void *)&ioctl_obj, (void __user *) arg,
			 sizeof(struct dx_dma_ioc_base))) {
			pr_err("copy_from_user failed.\n");
			return -EFAULT;
		}

		if (ioctl_obj.magic != DX_DMA_XCL_MAGIC) {
			pr_err("magic 0x%x !=  DX_DMA_XCL_MAGIC (0x%x).\n",
				ioctl_obj.magic, DX_DMA_XCL_MAGIC);
			return -ENOTTY;
		}
		return version_ioctl(xcdev, (void __user *)arg);
	case DX_DMA_IOCPERFGET:
		if (copy_from_user((void *)&ioctl_obj, (void __user *)arg,
			 sizeof(struct dx_dma_ioc_base))) {
			pr_err("copy_from_user failed.\n");
			return -EFAULT;
		}
		if (ioctl_obj.magic != DX_DMA_XCL_MAGIC) {
			pr_err("magic 0x%x != DX_DMA_XCL_MAGIC (0x%x).\n",
				ioctl_obj.magic, DX_DMA_XCL_MAGIC);
			return -ENOTTY;
		}
		return perf_get_ioctl(xcdev, (void __user *)arg);
	default:
		pr_err("UNKNOWN ioctl cmd 0x%x.\n", cmd);
		return -ENOTTY;
	}
	return 0;
}

/* A raw PFN mapping could outlive the tunnel and access a reused BAR. */
static const struct file_operations ctrl_fops = {
	.owner = THIS_MODULE,
	.open = char_open,
	.release = char_close,
	.read = char_ctrl_read,
	.write = char_ctrl_write,
	.unlocked_ioctl = char_ctrl_ioctl,
};

void dx_cdev_ctrl_init(struct dx_dma_cdev *xcdev)
{
	cdev_init(&xcdev->cdev, &ctrl_fops);
}
