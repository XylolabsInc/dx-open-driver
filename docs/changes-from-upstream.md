<!-- SPDX-License-Identifier: GPL-2.0-only
     Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. -->

# Changes from upstream

[`prepare.sh`](../driver/prepare.sh) stages the DEEPX v2.7.1 modules in an empty build directory and applies the patches in filename order. [`build.sh`](../driver/build.sh) compiles `dx_dma.ko` and `dxrt_driver.ko` with `DEVICE=m1 PCIE=deepx`. The package and both modules use the version in `dkms.conf`. The legacy message ioctl remains intact. [DEEPX v2.7.1](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/tree/v2.7.1), [`dkms.conf`](../driver/dkms.conf).

| Patch | Change and reason | Observed effect or open boundary |
| --- | --- | --- |
| [0001](../driver/patches/0001-dxm1-thunderbolt-usb4-resilience.patch) | Reference-count PCI binding identity separately from live BAR/DMA access. Carry the binding through readiness and stable-check, and pin each late-watch and firmware sysfs read. Let an explicit reboot timeout arm the late watch. | Normal and debug module builds passed. Physical Thunderbolt disconnect, reconnect, and suspend remain open. |
| [0002](../driver/patches/0002-dxm1-exec.patch) | Add ABI 3 coherent mapping and plans (`EXEC_SYNC`, shared-input `EXEC_BATCH` with disjoint outputs). Default to V1 for legacy and fast execution. Reject fast execution whenever V2 is selected. | Direct PCIe Qwen3-0.6B vocab projection: 5,999.59 to 4,078.12 µs (byte-identical); legacy DX-RT and repeated loads passed. |
| [0003](../driver/patches/0003-dxm1-dispatch-latency.patch) | Poll coherent eDMA, overlap H2D with queue lock, reduce message-RAM reads, poll reply slot, defer enqueue ACK; stop failed blocks before reuse; drop stale ISR copies. | 3.1.0 silicon: per-call wall minus firmware time dropped from 116.8 to 71.7 µs (byte-identical). |
| [0004](../driver/patches/0004-dxm1-v32-window-async-pdma.patch) | Dynamic window up to 4 MiB, polled SG, split `EXEC_SUBMIT`/`EXEC_WAIT`, and `EXEC_CHAIN`. | Both modules built; offline harnesses passed job, chain, and SG paths (no silicon timing). |
| [0005](../driver/patches/0005-dxm1-v32-abi3-cap-sg-blocks.patch) | Keep ABI 3 advertised mapping limit at 1 MiB for older callers; add tunable polled SG block cap. | Static review traced both capability replies and SG fallback. |
| [0006](../driver/patches/0006-dxm1-v32-sg-opt-in.patch) | Gate registered-buffer polling behind its own opt-in bit, cap SG blocks at 1 MiB, fail larger coherent allocations quickly under fragmentation. | Static review confirmed default dmaengine path and new bounds. |
| [0007](../driver/patches/0007-dxm1-v32-no-lockout.patch) | Retire matching error replies before validation, per-reply timeout, drop stale ACK, release lock on early errors, 64-bit chain offset math. | Static review traced error/close paths; device fence kept when retirement is uncertain. |
| [0008](../driver/patches/0008-dxm1-v32-free-held-dma.patch) | Retain memory after failed DMA stop; release after a later clean reset or device removal. | Static review traced reset/abandonment order; live repeat-failure reclaim open. |
| [0009](../driver/patches/0009-dxm1-v32-reclaim-hardening.patch) | Retain held memory on unreadable channel status, clear owed ACKs after on-time and late recovery, and keep obsolete fast sessions from fencing a newer recovery epoch. Report the effective SG cap and return `ENODEV` on a failed lock doorbell. | Static review traced the changed paths and lock order. |
| [0010](../driver/patches/0010-dxm1-kernel-7.3-and-high-queue.patch) | Use `strscpy` for the IRQ name, set the high-priority queue address for `--recover`, and provide the two exported DMAengine declarations that moved in Linux 7.4. | Build and card test history in [testing.md](testing.md#patch-verification). |

Measurements used AMD Ryzen 5 9600X (6C/12T), AMD B850, 64 GB (2x32 GB) DDR5-5200, 2 TB NVMe SSD (PCIe 5.0 x4, 32 GT/s), Ubuntu 26.04.1 LTS (Linux 7.0.0-48-generic), DEEPX DX-M1 (4 GB, PCIe 3.0 x4, 8 GT/s), firmware 2.7.6. Vocab head: same input/graph order, 10 warmups, 100 timed projections/mode. 3.1.0 dispatch: 8 LFM3-1.7B layer graphs, 300 calls/graph, 100 µs host gap ([testing.md](testing.md#dispatch-latency)).
