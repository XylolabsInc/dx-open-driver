// SPDX-License-Identifier: GPL-2.0-only
// Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc.
#ifndef DX_FAST_H
#define DX_FAST_H

#include <linux/ioctl.h>
#include <linux/types.h>

#define DX_FAST_VERSION 3U
#define DX_FAST_OPS 32U
#define DX_FAST_PLANS 1024U
#define DX_FAST_MAP_V3 (1U << 20)
#define DX_FAST_MAP (1U << 22)
#define DX_FAST_EXT_VERSION 4U
#define DX_FAST_ASYNC 1U
#define DX_FAST_SG 2U
#define DX_FAST_CHAIN 4U
#define DX_FAST_SG_BYTES (1U << 25)
#define DX_FAST_SG_BLOCKS 1024U
#define DX_FAST_CHAIN_MAX 8U
#define DX_FAST_SPIN 2000U
#define DX_FAST_SKIP_IN 1U
#define DX_FAST_SKIP_OUT 2U

struct dx_fast_caps {
	__u32 version, max_ops, max_plans, max_mapping, max_spin_us, channels;
};

struct dx_fast_graph {
	__u32 cmd_offset, commands, weight_offset, weight_bytes;
	__u32 output_bytes, output_arena;
};

/* All device offsets are relative to the identified DRAM base.
 * Zero host addresses select the coherent window after the results page.
 * Nonzero addresses identify existing exact-length registrations on this fd.
 */
struct dx_fast_plan {
	__u32 slot, count, flags, spin_us, input_offset, input_bytes;
	__aligned_u64 input_va, output_va;
	struct dx_fast_graph graph[DX_FAST_OPS];
};

#define DXRT_IOCTL_FAST_CAPS _IOR('D', 0x40, struct dx_fast_caps)
#define DXRT_IOCTL_FAST_PLAN _IOW('D', 0x41, struct dx_fast_plan)
/* EXEC takes an integer slot. The first mapped page returns one
 * dxrt_response_t per graph in plan order, valid only on success.
 */
#define DXRT_IOCTL_EXEC_SYNC _IO('D', 0x42)
#define DXRT_IOCTL_EXEC_BATCH _IO('D', 0x43)

/* ABI 4 extensions. ABI 3 clients compare FAST_CAPS.version for equality. */
struct dx_fast_caps_v2 {
	__u32 version, features, max_mapping, max_sg_bytes, max_sg_blocks, max_chain;
};

struct dx_fast_chain {
	__u32 count, slots[DX_FAST_CHAIN_MAX];
};

#define DXRT_IOCTL_FAST_CAPS_V2 _IOR('D', 0x44, struct dx_fast_caps_v2)
/* One outstanding slot (single or batch) per file. */
#define DXRT_IOCTL_EXEC_SUBMIT _IO('D', 0x45)
#define DXRT_IOCTL_EXEC_WAIT _IO('D', 0x46)
/* Synchronous. One result per single-graph plan, in chain order. */
#define DXRT_IOCTL_EXEC_CHAIN _IOW('D', 0x47, struct dx_fast_chain)

#endif
