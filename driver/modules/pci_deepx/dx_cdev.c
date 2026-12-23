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
#include <linux/err.h>

#include "dx_cdev.h"
#include "dx_sgdma_cdev.h"
#include "dx_cdev_ctrl.h"
#include "dx_lib.h"
#include "dx_pcie_api.h"

static struct class *g_edma_class;

static struct kmem_cache *cdev_cache;

static atomic_t xpdev_cnt = ATOMIC_INIT(0);

enum cdev_type {
	CHAR_USER,
	CHAR_EVENTS,
	CHAR_DMA_H2C,
	CHAR_DMA_C2H,
};

#ifdef DX_DEBUG_FS
static const char * const devnode_names[] = {
	DX_DMA_NODE_NAME "%d_npu_%d",
	DX_DMA_NODE_NAME "%d_events_%d",
	DX_DMA_NODE_NAME "%d_h2c_%d",
	DX_DMA_NODE_NAME "%d_c2h_%d",
};
#endif

enum xpdev_flags_bits {
	XDF_CDEV_USER,
	XDF_CDEV_EVENT,
	XDF_CDEV_SG,
};

static inline void xpdev_flag_set(struct dx_dma_pci_dev *xpdev,
				enum xpdev_flags_bits fbit)
{
	xpdev->flags |= 1 << fbit;
}

static inline void xcdev_flag_clear(struct dx_dma_pci_dev *xpdev,
				enum xpdev_flags_bits fbit)
{
	xpdev->flags &= ~(1 << fbit);
}

static inline int xpdev_flag_test(struct dx_dma_pci_dev *xpdev,
				enum xpdev_flags_bits fbit)
{
	return xpdev->flags & (1 << fbit);
}

int dx_cdev_check(const char *fname, struct dx_dma_cdev *xcdev, bool check_engine)
{
	// struct dw_edma *dw;

	if (!xcdev || xcdev->magic != MAGIC_CHAR) {
		pr_info("%s, xcdev 0x%p, magic 0x%lx.\n",
			fname, xcdev, xcdev ? xcdev->magic : 0xFFFFFFFF);
		return -EINVAL;
	}

	// xdev = xcdev->xdev;
	// if (!xdev || xdev->magic != MAGIC_DEVICE) {
	// 	pr_info("%s, xdev 0x%p, magic 0x%lx.\n",
	// 		fname, xdev, xdev ? xdev->magic : 0xFFFFFFFF);
	// 	return -EINVAL;
	// }

	return 0;
}

static void xpdev_release(struct kref *ref)
{
	struct dx_dma_pci_dev *xpdev = container_of(ref, struct dx_dma_pci_dev, lifetime);

	dx_pcie_put(xpdev->dw);
	kfree(xpdev);
}

struct dw_edma *dx_cdev_begin(struct dx_dma_cdev *xcdev)
{
	struct dw_edma *dw = xcdev->xpdev->dw;

	return dx_pcie_io_begin(dw->idx, dw);
}

int char_open(struct inode *inode, struct file *file)
{
	struct dx_dma_cdev *xcdev = container_of(inode->i_cdev, struct dx_dma_cdev, cdev);
	struct dw_edma *dw __free(dx_pcie_io) = dx_cdev_begin(xcdev);

	if (!dw || !dx_pcie_ready(dw))
		return -ENODEV;
	get_device(&xcdev->node);
	file->private_data = xcdev;
	return 0;
}

int char_close(struct inode *inode, struct file *file)
{
	struct dx_dma_cdev *xcdev = file->private_data;

	file->private_data = NULL;
	put_device(&xcdev->node);
	return 0;
}

static int destroy_xcdev(struct dx_dma_cdev *xcdev)
{
	if (xcdev->cdev_added) {
		cdev_device_del(&xcdev->cdev, &xcdev->node);
		xcdev->cdev_added = false;
		put_device(&xcdev->node);
	}
	return 0;
}

#ifdef DX_DEBUG_FS
static void dx_node_release(struct device *dev)
{
	struct dx_dma_cdev *xcdev = container_of(dev, struct dx_dma_cdev, node);

	kref_put(&xcdev->xpdev->lifetime, xpdev_release);
}

static int create_xcdev(struct dx_dma_pci_dev *xpdev, struct dx_dma_cdev *xcdev,
			int bar, enum cdev_type type, u16 cnt)
{
	int rv;
	int minor;
	dev_t dev;

	spin_lock_init(&xcdev->lock);
	/* new instance? */
	if (!xpdev->major) {
		/* allocate a dynamically allocated char device node */
		rv = alloc_chrdev_region(&dev, DX_DMA_MINOR_BASE,
					DX_DMA_MINOR_COUNT, DX_DMA_NODE_NAME);

		if (rv) {
			pr_err("unable to allocate cdev region %d.\n", rv);
			return rv;
		}
		xpdev->major = MAJOR(dev);
	}

	/*
	 * do not register yet, create kobjects and name them,
	 */
	xcdev->magic = MAGIC_CHAR;
	xcdev->xpdev = xpdev;
	xcdev->cdev_added = false;
	xcdev->bar = bar;
	xcdev->npu_id = cnt;

	switch (type) {
	case CHAR_USER:
		/* minor number is type index for non-SGDMA interfaces */
		minor = type + cnt;
		dx_cdev_ctrl_init(xcdev);
		break;
	case CHAR_DMA_H2C:
		minor = 32 + cnt;
		xcdev->write = false;
		dx_cdev_sgdma_init(xcdev);
		break;
	case CHAR_DMA_C2H:
		minor = 36 + cnt;
		xcdev->write = true;
		dx_cdev_sgdma_init(xcdev);
		break;
	case CHAR_EVENTS:
		minor = 10 + cnt;
		dx_cdev_event_init(xcdev, cnt);
		break;
	default:
		return -EINVAL;
	}
	xcdev->cdevno = MKDEV(xpdev->major, minor);
	xcdev->cdev.owner = THIS_MODULE;

	/* Each embedded device pins xpdev through the final cdev reference,
	 * including opens racing device_add failure or device_del.
	 */
	kref_get(&xpdev->lifetime);
	device_initialize(&xcdev->node);
	xcdev->node.release = dx_node_release;
	xcdev->node.class = g_edma_class;
	xcdev->node.parent = &xpdev->pdev->dev;
	xcdev->node.devt = xcdev->cdevno;
	rv = dev_set_name(&xcdev->node, devnode_names[type], xpdev->dw->idx, cnt);
	if (!rv)
		rv = cdev_device_add(&xcdev->cdev, &xcdev->node);
	if (rv) {
		put_device(&xcdev->node);
		return rv;
	}
	xcdev->cdev_added = true;
	return 0;
}
#endif

static void xpdev_destroy_interfaces(struct dx_dma_pci_dev *xpdev)
{
	struct dw_edma *dw = xpdev->dw;
	int i;
	int rv;
	int user_count = dw ? min_t(int, dw->user_bar_cnt,
					 ARRAY_SIZE(xpdev->user_cdev)) : 0;

	/* iterate over channels */
	for (i = 0; i < xpdev->h2c_channel_max; i++) {
		/* remove SG DMA character device */
		rv = destroy_xcdev(&xpdev->sgdma_h2c_cdev[i]);
		if (rv < 0)
			pr_err("Failed to destroy h2c xcdev %d error :0x%x\n",
					i, rv);
	}
	for (i = 0; i < xpdev->c2h_channel_max; i++) {
		rv = destroy_xcdev(&xpdev->sgdma_c2h_cdev[i]);
		if (rv < 0)
			pr_err("Failed to destroy c2h xcdev %d error 0x%x\n",
					i, rv);
	}

	for (i = 0; i < xpdev->user_max; i++) {
		rv = destroy_xcdev(&xpdev->events_cdev[i]);
		if (rv < 0)
			pr_err("Failed to destroy cdev event %d error 0x%x\n",
				i, rv);
	}

	/* remove user character device */
	for (i = 0; i < user_count; i++) {
		rv = destroy_xcdev(&xpdev->user_cdev[i]);
		if (rv < 0)
			pr_err("Failed to destroy user cdev %d error 0x%x\n",
				i, rv);
	}

	if (xpdev->major) {
		unregister_chrdev_region(
				MKDEV(xpdev->major, DX_DMA_MINOR_BASE),
				DX_DMA_MINOR_COUNT);
		xpdev->major = 0;
	}

	dbg_sg("xpdev_destroy_interfaces success!!\n");
}

static void xpdev_free(struct dx_dma_pci_dev *xpdev)
{
	struct dw_edma *dw = xpdev->dw;

	xpdev_destroy_interfaces(xpdev);
	if (dw && dw->xpdev == xpdev)
		dw->xpdev = NULL;
	atomic_dec(&xpdev_cnt);
	pr_info("xpdev 0x%p, cnt:%d dx_dma_device_close.\n", xpdev, atomic_read(&xpdev_cnt));
	kref_put(&xpdev->lifetime, xpdev_release);
}

static struct dx_dma_pci_dev *xpdev_alloc(struct pci_dev *pdev, struct dw_edma *dw)
{
	struct dx_dma_pci_dev *xpdev = kmalloc(sizeof(*xpdev), GFP_KERNEL);

	if (!xpdev)
		return NULL;
	memset(xpdev, 0, sizeof(*xpdev));

	kref_init(&xpdev->lifetime);
	dx_pcie_get(dw);
	xpdev->magic = MAGIC_DEVICE;
	xpdev->pdev = pdev;
	xpdev->user_max = 16;
	xpdev->h2c_channel_max = min_t(u16, dw->rd_ch_cnt,
					 DX_H2C_DATA_CH_CNT);
	xpdev->c2h_channel_max = dw->wr_ch_cnt;

	atomic_inc(&xpdev_cnt);
	dbg_sg("xpedv allocation success(p:%p, cnt:%d\n", xpdev, atomic_read(&xpdev_cnt));

	return xpdev;
}

int xpdev_create_interfaces(struct dw_edma_chip *chip)
{
	struct dx_dma_pci_dev *xpdev = NULL;
	struct pci_dev *pdev = chip->dw->pdev;
#ifdef DX_DEBUG_FS
	int rv;
	int i;
#endif

	xpdev = xpdev_alloc(pdev, chip->dw);
	if (!xpdev)
		return -ENOMEM;
	xpdev->dw = chip->dw;
	chip->dw->xpdev = xpdev;

#ifdef DX_DEBUG_FS
	/* initialize events character device */
	// for (i = 0; i < xpdev->user_max; i++) {
	// 	rv = create_xcdev(xpdev, &xpdev->events_cdev[i], 0, CHAR_EVENTS, i);
	// 	if (rv < 0) {
	// 		pr_err("create char event %d failed, %d.\n", i, rv);
	// 		goto fail;
	// 	}
	// }
	// xpdev_flag_set(xpdev, XDF_CDEV_EVENT);

	/* iterate over channels */
	for (i = 0; i < xpdev->h2c_channel_max; i++) {
		rv = create_xcdev(xpdev, &xpdev->sgdma_h2c_cdev[i], 0, CHAR_DMA_H2C, i);
		if (rv < 0) {
			pr_err("create char h2c %d failed, %d.\n", i, rv);
			goto fail;
		}
	}

	for (i = 0; i < xpdev->c2h_channel_max; i++) {
		rv = create_xcdev(xpdev, &xpdev->sgdma_c2h_cdev[i], 0, CHAR_DMA_C2H, i);
		if (rv < 0) {
			pr_err("create char c2h %d failed, %d.\n", i, rv);
			goto fail;
		}
	}
	xpdev_flag_set(xpdev, XDF_CDEV_SG);

	/* initialize user character device */
	for (i = 0; i < chip->dw->user_bar_cnt; i++)	{
		rv = create_xcdev(xpdev, &xpdev->user_cdev[i], chip->dw->npu_region[i].bar_num, CHAR_USER, i);
		if (rv < 0) {
			pr_err("create_char_%d (user_cdev) failed\n", i);
			goto fail;
		}
	}
	xpdev_flag_set(xpdev, XDF_CDEV_USER);
#endif
	dbg_sg("%s dx_dma%d, pdev 0x%p, xpdev 0x%p, dw 0x%p, usr %d, ch %d,%d.\n",
		dev_name(&pdev->dev), chip->dw->idx, pdev, xpdev, chip->dw,
		xpdev->user_max, xpdev->h2c_channel_max,
		xpdev->c2h_channel_max);

	return 0;

#ifdef DX_DEBUG_FS
fail:
	xpdev_free(xpdev);
	return rv;
#endif
}
EXPORT_SYMBOL_GPL(xpdev_create_interfaces);

void xpdev_release_interfaces(struct dx_dma_pci_dev *xpdev)
{
	if (!xpdev)
		return;

	dbg_sg("Release - xpdev 0x%p.\n", xpdev);
	xpdev_free(xpdev);
}
EXPORT_SYMBOL_GPL(xpdev_release_interfaces);

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(6, 2, 0))
static char *dx_dma_devnode(const struct device *dev, umode_t *mode)
#else
static char *dx_dma_devnode(struct device *dev, umode_t *mode)
#endif
{
	if (mode)
		*mode = 0660;
	return NULL;
}

int dx_cdev_init(void)
{
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(6, 4, 0))
	g_edma_class = class_create(DX_DMA_NODE_NAME);
#else
	g_edma_class = class_create(THIS_MODULE, DX_DMA_NODE_NAME);
#endif
	if (IS_ERR(g_edma_class)) {
		pr_err(DX_DMA_NODE_NAME ": failed to create class");
		return -EINVAL;
	}
	g_edma_class->devnode = dx_dma_devnode;

	/* using kmem_cache_create to enable sequential cleanup */
	cdev_cache = kmem_cache_create("cdev_cache",
					sizeof(struct cdev_async_io), 0,
					SLAB_HWCACHE_ALIGN, NULL);

	if (!cdev_cache) {
		pr_info("memory allocation for cdev_cache failed. OOM\n");
		return -ENOMEM;
	}
	return 0;
}
EXPORT_SYMBOL_GPL(dx_cdev_init);

void dx_cdev_cleanup(void)
{
	dbg_sg("%s: cdev_cache:%p, g_edma_class:%p\n", 
		__func__, cdev_cache, g_edma_class);

	if (cdev_cache)
		kmem_cache_destroy(cdev_cache);

	if (g_edma_class)
		class_destroy(g_edma_class);
}
EXPORT_SYMBOL_GPL(dx_cdev_cleanup);
