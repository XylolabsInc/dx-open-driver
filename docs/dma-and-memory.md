<!-- SPDX-License-Identifier: GPL-2.0-only -->

# DMA and memory

The plan's command, weight and activation offsets are relative to the DRAM base from `IDENTIFY`. The mapping at file offset zero is host DMA storage. Its first page holds results and optional trace records. Zero host addresses in a plan select the coherent data area after that page. Nonzero addresses identify exact-length input and output registrations on the same file. [Plan layout and mapping](../driver/patches/0002-dxm1-exec.patch)

## Choosing storage

| Storage | Use and ownership, from the driver |
| --- | --- |
| Coherent window | Map shared, read/write and without execute permission. The driver allocates the page-rounded request size. The mapping needs exclusive use of the device and a DMA device that can map coherent memory. Size it for results, input, and the returned output span. |
| Registered user buffers | Register before mapping. The driver pins and maps pages for the specified direction and checks the file owner and exact transfer extent. A results-only mapping suffices when the plans use registered buffers. The pins count against `RLIMIT_MEMLOCK` and the driver's registration limits. |
| Legacy per-transfer mapping | The message path can submit transfers from unregistered user buffers. This incurs mapping work per transfer and remains available to clients of the original ioctl. |

These rules are enforced by the [window and registration code](../driver/patches/0002-dxm1-exec.patch) and the [extension code](../driver/patches/0004-dxm1-v32-window-async-pdma.patch). With the current series, `FAST_CAPS` remains at 1 MiB and `FAST_CAPS_V2` reports 4 MiB. A larger window uses a no-retry allocation path, so an ABI 4 caller should handle `ENOMEM` by trying a smaller mapping or using registered I/O. [Allocation policy](../driver/patches/0006-dxm1-v32-sg-opt-in.patch)

For a shared-input batch the driver copies the input once. Each graph uses the same starting offset with a larger declared input extent, which places its output after the earlier output arenas. The return transfer covers the gaps between outputs and ends at the last graph's valid output extent. Give every graph enough room for its full output arena on device even if the host reads a shorter range. The DX-M1 batch tests reproduced the serial outputs byte for byte with this layout. [Shared-input plan](../driver/patches/0002-dxm1-exec.patch) and [test conditions](testing.md)

## Copy engines and fallback

With the default mask, small coherent transfers program eDMA channel zero directly and poll. The polled path shares channel ownership and the run lock with dmaengine. Registered buffers use dmaengine by default. With the SG bit enabled, the driver can coalesce adjacent mapped addresses and split long entries into blocks of at most 1 MiB, respecting DMA segment limits. The limit is 32 MiB per direction. A busy channel or excessive block count falls back before the first DMA doorbell. If a transfer fails after partial progress, it fails the job and skips replay. Trace words 37 and 38 count polled blocks in the host-to-device and device-to-host directions. A zero count can also mean that direction was skipped. [Poll path](../driver/patches/0003-dxm1-dispatch-latency.patch), [SG implementation](../driver/patches/0004-dxm1-v32-window-async-pdma.patch), and [SG limits](../driver/patches/0006-dxm1-v32-sg-opt-in.patch)

On a failed stop the driver retains the affected coherent window or quarantines the registration. Quarantined pages remain pinned and charged, but disappear from registration lookup. Keep the memory held until the engine is safe, even after the owning file closes. [Reclaim and reset ordering](recovery-and-reset.md#held-memory)
