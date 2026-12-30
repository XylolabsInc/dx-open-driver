// SPDX-License-Identifier: GPL-2.0
// Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc.
// Modified 2026-12-14 for DX-M1 PCIe and runtime support.
/*
 * Copyright (c) 2022-2023 DeepX, Inc. and/or its affiliates.
 * DeepX eDMA PCIe driver
 *
 * Author: Taegyun An <atg@deepx.ai>
 */
/* Modified again by Jiyong Youn (hletrd), Xylolabs Inc., last on 2026-12-15. */
#ifndef _DX_PCIE_API_H
#define _DX_PCIE_API_H

#include <linux/cleanup.h>
#include <linux/poll.h>
#include <dx_message.h>

enum mem_type {
	USER_SPACE_BUF   = 0,
	KERNEL_SPACE_BUF = 1,
};

typedef enum _dx_msg_dir_t {
    DX_MSG_SEND = 1,
    DX_MSG_RECV = 2,
} dx_msg_dir_t;

/* Request queue type */
typedef enum _req_queue_t {
    DX_NORMAL_QUEUE0    = 0,
    DX_NORMAL_QUEUE1    = 1,
    DX_NORMAL_QUEUE2    = 2,
    DX_NORMAL_QUEUE_MAX = 3,
    DX_HIGH_QUEUE       = 3,
    DX_QUEUE_MAX        = 4
} req_queue_t;

/* PCIe Information */
struct deepx_pcie_info {
    unsigned int    driver_version;
    unsigned char   bus;
    unsigned char   dev;
    unsigned char   func;
    int             speed; /* GEN1, GEN2...*/
    int             width; /* 1, 2, 4 */
};

/*
 * A file reference pins only the device identity. Each operation also
 * needs a live binding, held until the last use of any BAR or DMA object.
 * Pass NULL for expected only when discovering the current binding.
 */
struct dw_edma;
struct dw_edma *dx_pcie_io_begin(int id, struct dw_edma *expected);
void dx_pcie_io_end(struct dw_edma *dw);
DEFINE_FREE(dx_pcie_io, struct dw_edma *, if (_T) dx_pcie_io_end(_T))
void dx_pcie_get(struct dw_edma *dw);
void dx_pcie_put(struct dw_edma *dw);
bool dx_pcie_detached(struct dw_edma *dw);
bool dx_pcie_ready(struct dw_edma *dw);

struct dx_fast_window;
struct vm_area_struct;
struct dx_fast_window *dx_fast_window_map(struct dw_edma *dw,
                                         struct vm_area_struct *vma, void **cpu);
void dx_fast_window_free(struct dx_fast_window *w);
long dx_fast_quiesce_seq(struct dw_edma *dw);
u32 dx_fast_sg_blocks(void);
void dx_fast_window_retire(struct dw_edma *dw, struct dx_fast_window *w,
			   bool unsafe, long seq);
void dx_fast_quiesced(struct dw_edma *dw, long seq);
void dx_fast_responses(struct dw_edma *dw, u8 mode);
int dx_fast_transfer(struct dw_edma *dw, struct dx_fast_window *w, void *owner,
                     u64 ep, u64 va, size_t offset, u32 len, bool write, u32 spin_us);
struct dx_reg_buf;
struct dx_fast_block;
struct dx_fast_xfer {
	struct dx_reg_buf *reg;
	struct dx_fast_block *next;
	struct scatterlist *sgl;
	u32 orig_nents, remaining;
	u64 ep, deadline;
	void *chan, *lock;
	int epoch, run;
	bool write, active;
	bool unsafe;	/* failed and could not be stopped: keep the window */
};
int dx_fast_pdma_start(struct dw_edma *dw, struct dx_fast_window *w, u64 ep,
		       size_t offset, u32 len, bool write, struct dx_fast_xfer *x);
int dx_fast_pdma_sg(struct dw_edma *dw, struct dx_fast_window *w, void *owner,
		    u64 ep, u64 va, u32 len, bool write, struct dx_fast_xfer *x);
int dx_fast_notify(struct dw_edma *dw, u32 queue, u8 lock);
int dx_fast_pdma_wait(struct dw_edma *dw, struct dx_fast_xfer *x, u32 spin_us);
int dx_fast_resp_peek(struct dw_edma *dw, int ch, u32 id, void *response);
u32 dx_fast_resp_id(struct dw_edma *dw, int ch);

/* PCIe EXternal API */
int dx_sgdma_init(int dev_id);
void dx_sgdma_deinit(int dev_id);
int dx_pcie_reset_dma_channels(int dev_id);
ssize_t dx_sgdma_write(char *dest, u64 src, size_t count, int dev_id, int dma_ch, bool npu_run, enum mem_type type, dma_addr_t dma_addr);
ssize_t dx_sgdma_read(char *src, u64 dest, size_t count, int dev_id, int dma_ch, enum mem_type type);

/* Persistent user-buffer registration. A registered buffer is pinned and
 * DMA-mapped once; every later transfer on it skips pin/map/unmap entirely.
 * @owner is an opaque per-fd token used to reclaim registrations on close. */
int dx_sgdma_register_buffer(int dev_id, void *va, size_t size, bool write, void *owner);
int dx_sgdma_unregister_buffer(int dev_id, void *va, bool write, void *owner);
void dx_sgdma_unregister_owner(void *owner);
unsigned int dx_pcie_interrupt(int dev_id, int irq_id);
void dx_pcie_interrupt_clear(int dev_id, int irq_id);
unsigned int dx_pcie_interrupt_wakeup(int dev_id, int irq_id);
unsigned int dx_pcie_interrupt_event_wakeup(int dev_id);
void __iomem *dx_pcie_get_message_area(u32 dev_id);
void __iomem *dx_pcie_get_log_area(u32 dev_id);
void __iomem *dx_pcie_get_dl_area(u32 dev_id);
void __iomem *dx_pcie_get_request_queue(u32 dev_id, u32 priority);
void __iomem *dx_pcie_get_response_queue(u32 dev_id, int dma_ch);
int dx_pcie_clear_response_queue(u32 dev_id);
int dx_pcie_is_response_queue_empty(u32 dev_id, int dma_ch);
int dx_pcie_dequeue_response(u32 dev_id, int dma_ch, dx_pcie_response_t* response);
uint32_t dx_pcie_get_dev_num(void);
u64 dx_pcie_get_download_region(int dev_id);
u32 dx_pcie_get_download_size(int dev_id);
u64 dx_pcie_get_booting_region(int dev_id, int id);
bool dx_pcie_test_and_clear_init_completed(int dev_id);
void dx_pcie_set_init_completed(int dev_id);
void dx_pcie_dequeue_event_response(u32 dev_id, dx_pcie_dev_event_t* response);
int dx_pcie_is_event_pending(u32 dev_id);
void dx_pcie_enqueue_event_response(u32 dev_id, uint32_t err_code);
void dx_pcie_enqueue_recovery_event(u32 dev_id, uint32_t subcode,
				    uint32_t reason,
				    uint32_t recovery_count,
				    uint32_t recovery_fail_count,
				    uint32_t dev_state);
/*
 * dx_pcie_enqueue_abort_event - Enqueue an ERROR event carrying an
 * err_code plus DMA channel-status snapshot.  Originally used for
 * true DMA aborts; reused by the RT module's link-flap path with
 * err_code=ERR_PCIE_LINK_DOWN_CH<n> (== ERR_PCIE_DMA_CH<n>_ABORT)
 * and zeroed status fields so legacy user-space sees a familiar
 * abort shape while new handlers can distinguish link-flap via
 * the parallel RECOVERY event.
 */
void dx_pcie_enqueue_abort_event(u32 dev_id, uint32_t err_code,
				 uint32_t dma_err_status,
				 const uint32_t *wr_ch_sts,
				 const uint32_t *rd_ch_sts);
void dx_pcie_clear_event_response(u32 dev_id);
void dx_pcie_get_driver_info(struct deepx_pcie_info *info, int dev_id);
void dx_pcie_notify_msg_to_device(u32 dev_id);
int dx_pcie_try_notify_msg_to_device(u32 dev_id);
void dx_pcie_send_stable_check(u32 dev_id);
int dx_pcie_notify_req_to_device(u32 dev_id, u32 queue, u8 lock);

/* Response/Event callbacks from ISR to RT module */
void dx_pcie_register_response_callback(u32 dev_id, dx_pcie_response_cb_t cb, void *data);
void dx_pcie_unregister_response_callback(u32 dev_id);
void dx_pcie_register_event_callback(u32 dev_id, dx_pcie_event_cb_t cb, void *data);
void dx_pcie_unregister_event_callback(u32 dev_id);

/* Link-state event callback — fires when link-health worker
 * detects an EP-initiated link drop / restore. */
void dx_pcie_register_link_event_callback(u32 dev_id,
					  dx_pcie_link_event_cb_t cb,
					  void *data);
void dx_pcie_unregister_link_event_callback(u32 dev_id);
bool dx_edma_is_vm_env(u32 dev_id);
void dx_edma_set_hw_msi(u32 dev_id, u32 addr_lo, u32 addr_hi, u32 data,
			u32 nr_vectors);

#endif /*_DX_PCIE_API_H*/
