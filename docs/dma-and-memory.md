<!-- SPDX-License-Identifier: GPL-2.0-only
     Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. -->

# DMA and memory

Plan command, weight, and activation offsets are relative to the DRAM base from `IDENTIFY`. Mapping at file offset 0 allocates host DMA storage (page 0 holds results and optional trace records). Zero host addresses select the coherent area after page 0; nonzero addresses reference exact-length registered buffers on the same fd ([patch 0002](../driver/patches/0002-dxm1-exec.patch)).

## Choosing storage

| Storage | Ownership and limits |
| --- | --- |
| Coherent window | Shared, read/write, non-executable `mmap`; page-rounded allocation requiring exclusive device use and coherent DMA. Size for results, input, and returned output span. |
| Registered user buffers | Register before `mmap`; driver pins/maps pages for the given direction and enforces fd owner and exact transfer extent. Results-only `mmap` suffices when all plans use registered buffers. Charged to `RLIMIT_MEMLOCK` and driver registration caps. |
| Legacy per-transfer mapping | Unregistered user buffers on `DXRT_IOCTL_MESSAGE`, mapped per transfer. |

Enforced in [patch 0002](../driver/patches/0002-dxm1-exec.patch) and [patch 0004](../driver/patches/0004-dxm1-v32-window-async-pdma.patch). `FAST_CAPS` stays at 1 MiB; `FAST_CAPS_V2` reports 4 MiB with a no-retry allocator, so ABI 4 callers fall back to smaller windows or registered I/O on `ENOMEM` ([patch 0006](../driver/patches/0006-dxm1-v32-sg-opt-in.patch)).

In a shared-input batch, input copies once. Each graph shares the start offset with a larger declared input extent so its output follows earlier output arenas; D2H covers gaps through the last graph's valid output extent. Reserve full device output arenas even when host reads less. DX-M1 batch runs matched serial outputs byte for byte ([patch 0002](../driver/patches/0002-dxm1-exec.patch), [testing.md](testing.md)).

## Copy engines and fallback

By default, small coherent transfers program and poll eDMA channel 0 directly (sharing run and ownership locks with dmaengine), while registered buffers use dmaengine.

Setting `fast_opt` bit 9 enables polled SG for registered buffers (coalescing adjacent segments, splitting at 1 MiB within segment limits, up to 32 MiB per direction). Busy channels or excessive block counts fall back to dmaengine before the first doorbell; partial failures abort without replay. Trace words 37 and 38 count H2D and D2H polled blocks (`0` means skipped or dmaengine; [patch 0003](../driver/patches/0003-dxm1-dispatch-latency.patch), [patch 0004](../driver/patches/0004-dxm1-v32-window-async-pdma.patch), [patch 0006](../driver/patches/0006-dxm1-v32-sg-opt-in.patch)).

On a failed stop, the driver retains the coherent window or quarantines the registration (still pinned/charged, hidden from lookup) past file close until the engine is safe ([recovery-and-reset.md](recovery-and-reset.md#held-memory)).
