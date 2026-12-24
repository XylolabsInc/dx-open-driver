<!-- SPDX-License-Identifier: GPL-2.0-only
     Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. -->

# Changes from upstream

[`prepare.sh`](../driver/prepare.sh) copies [DEEPX v2.7.0](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/tree/v2.7.0) and applies these patches in order. The message ioctl is unchanged.

| Patch | What and why |
| --- | --- |
| [0001](../driver/patches/0001-dxm1-thunderbolt-usb4-resilience.patch) | Survive unplugging: open files keep a reference to the device but not to its registers and DMA memory; removal wakes waiting calls and stops DMA first. Restore the PCI settings after a link loss and keep the card powered. |
| [0002](../driver/patches/0002-dxm1-exec.patch) | Add a shared DMA window, plans, `EXEC_SYNC` and `EXEC_BATCH` (ABI 3). |
| [0003](../driver/patches/0003-dxm1-dispatch-latency.patch) | Poll small DMA transfers and replies, overlap the input copy with the queue lock and read fewer registers, for less time per call. |
| [0004](../driver/patches/0004-dxm1-v32-window-async-pdma.patch) | Add a window of up to 4 MiB, polled SG, `EXEC_SUBMIT`/`EXEC_WAIT` and `EXEC_CHAIN` (ABI 4). |
| [0005](../driver/patches/0005-dxm1-v32-abi3-cap-sg-blocks.patch) | Keep reporting 1 MiB to ABI 3 callers. Add a limit for polled SG blocks. |
| [0006](../driver/patches/0006-dxm1-v32-sg-opt-in.patch) | Polled SG only on request, with blocks of up to 1 MiB. Large window requests fail quickly when memory is fragmented. |
| [0007](../driver/patches/0007-dxm1-v32-no-lockout.patch) | A wrong or late reply ends only its own session. Fence the card only if a request may still be running. |
| [0008](../driver/patches/0008-dxm1-v32-free-held-dma.patch) | Free the memory of an abandoned transfer after a later reset or when the card is removed. |
| [0009](../driver/patches/0009-dxm1-v32-reclaim-hardening.patch) | Keep that memory if the channel state can't be read. Clear open acknowledgments after a link recovery. Return `ENODEV` if a doorbell fails. |
| [0010](../driver/patches/0010-dxm1-kernel-7.3-and-high-queue.patch) | Replace `strncpy`, which Linux 7.2 and later no longer have, with `strscpy`. Set the address of the high-priority queue, which `--recover` had written to a wrong place. |
