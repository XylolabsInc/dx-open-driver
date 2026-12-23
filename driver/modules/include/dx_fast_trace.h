// SPDX-License-Identifier: GPL-2.0-only
// Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc.
#ifndef DX_FAST_TRACE_H
#define DX_FAST_TRACE_H

#include <linux/ktime.h>
#include <linux/smp.h>
#include <linux/types.h>

/* Per-call phase stamps for the fast ABI. Armed only while dxrt_driver's
 * fast_trace parameter is set; copied to byte 2048 of the results page.
 * Slots 1..29 are CLOCK_MONOTONIC ns, slots 30.. are raw values.
 */
#define DX_FT_MAGIC 0x44585452U
#define DX_FT_DEVS 4
#define DX_FT_PAGE_OFFSET 2048

enum {
	DX_FT_ENTRY = 1,
	DX_FT_H2D = 2,		/* +0 prep, +1 bell, +2 isr, +3 cb, +4 seen, +5 exit */
	DX_FT_SUB_START = 8,
	DX_FT_SUB_FULL,
	DX_FT_SUB_LOCKBELL,
	DX_FT_SUB_LOCKED,
	DX_FT_SUB_ENQ,
	DX_FT_SUB_UNLOCK,
	DX_FT_SUB_IRQDONE,
	DX_FT_RESP_ISR = 15,
	DX_FT_RESP_READ,
	DX_FT_REAP_SEEN,
	DX_FT_D2H = 18,		/* same layout as DX_FT_H2D */
	DX_FT_EXIT = 24,
	DX_FT_RAW = 30,
	DX_FT_CPU = 30,
	DX_FT_RESP_CPU,
	DX_FT_H2D_CPU,
	DX_FT_D2H_CPU,
	DX_FT_BAR_NS,
	DX_FT_OPTS,
	DX_FT_POLLS,
	DX_FT_H2D_BLOCKS,	/* zero for dmaengine */
	DX_FT_D2H_BLOCKS,
	DX_FT_SLOTS = 40,
};

enum { DX_FT_PREP, DX_FT_BELL, DX_FT_ISR, DX_FT_CB, DX_FT_SEEN, DX_FT_XEXIT };

struct dx_fast_trace {
	bool armed;
	u64 t[DX_FT_SLOTS];
};

extern struct dx_fast_trace dx_fast_tr[DX_FT_DEVS];

static inline bool dx_ft_on(int dev)
{
	return (unsigned int)dev < DX_FT_DEVS && unlikely(READ_ONCE(dx_fast_tr[dev].armed));
}

static inline void dx_ft_set(int dev, int slot, u64 v)
{
	if (dx_ft_on(dev))
		WRITE_ONCE(dx_fast_tr[dev].t[slot], v);
}

static inline void dx_ft_first(int dev, int slot, u64 v)
{
	if (dx_ft_on(dev) && !READ_ONCE(dx_fast_tr[dev].t[slot]))
		WRITE_ONCE(dx_fast_tr[dev].t[slot], v);
}

static inline void dx_ft_stamp(int dev, int slot)
{
	if (dx_ft_on(dev))
		WRITE_ONCE(dx_fast_tr[dev].t[slot], ktime_get_ns());
}

/* Transfer phases: write == host-to-device. */
static inline void dx_ft_xfer(int dev, bool write, int phase)
{
	dx_ft_stamp(dev, (write ? DX_FT_H2D : DX_FT_D2H) + phase);
}

#endif
