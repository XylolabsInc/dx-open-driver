<!-- SPDX-License-Identifier: GPL-2.0-only
     Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. -->

# Changes from upstream

`driver/modules` started as a copy of [DEEPX v2.7.1](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/tree/v2.7.1) without `pci_deepx/README.md`; all other files were unchanged. Each change is a commit of its own. Up to v0.1.3 they were patches with the same numbers on DEEPX v2.7.0 ([patches in v0.1.3](https://github.com/XylolabsInc/dx-open-driver/tree/v0.1.3/driver/patches)). The message ioctl is unchanged.

| Change | Date | What and why |
| ---: | --- | --- |
| 1 | 2026-12-13 | Survive unplugging: open files keep a reference to the device but not to its registers and DMA memory; removal wakes waiting calls and stops DMA first. Restore the PCI settings after a link loss and keep the card powered. |
| 2 | 2026-12-14 | Add a shared DMA window, plans, `EXEC_SYNC` and `EXEC_BATCH` (ABI 3). |
| 3 | 2026-12-14 | Poll small DMA transfers and replies, overlap the input copy with the queue lock and read fewer registers, for less time per call. |
| 4 | 2026-12-14 | Add a window of up to 4 MiB, polled SG, `EXEC_SUBMIT`/`EXEC_WAIT` and `EXEC_CHAIN` (ABI 4). |
| 5 | 2026-12-15 | Keep reporting 1 MiB to ABI 3 callers. Add a limit for polled SG blocks. |
| 6 | 2026-12-15 | Polled SG only on request, with blocks of up to 1 MiB. Large window requests fail quickly when memory is fragmented. |
| 7 | 2026-12-15 | An error reply ends only its own session. Each reply has its own time limit of 3 s; the card is fenced only if a request may still be running. |
| 8 | 2026-12-15 | Free the memory of an abandoned transfer after a later reset or when the card is removed. |
| 9 | 2026-12-15 | Keep that memory if the channel state can't be read. Clear open acknowledgments after a link recovery. Return `ENODEV` if a doorbell fails. |
| 10 | 2026-12-22 | Replace `strncpy`, which Linux 7.2 and later no longer have, with `strscpy`. Set the address of the high-priority queue. Without it, `--recover` wrote to a wrong address on the card. |
| 11 | 2026-12-30 | Drop replies left over from before `dxrt_driver` was reloaded, so that a new request can't receive an old reply. |
| 12 | 2026-12-30 | End a wait for the card's acknowledgment with `ENODEV` when the card is removed, instead of holding the removal until the time limit. |
| 13 | 2026-12-30 | A signal that ends an event wait now returns an error to the caller instead of an empty event. |
| 14 | 2026-12-30 | Serialize recovery with link changes and resets. A readiness check or manual recovery that a newer link-down or reset had overtaken could still report the card ready, hung or recovered, clear newer events or send it a command. A link-up now also ends open fast sessions. |
| 15 | 2026-12-31 | Bound caller and card lengths: a firmware upload or update is refused unless it fits its 1 MiB buffer or download area, mailbox payloads must fit the data area, and memory transfer ranges are checked without a sum that can wrap, a DMA of length 0 is refused, the device memory window comes from the card's own reply instead of the caller's buffer, and replies no longer carry unset kernel stack bytes. The transfer profiler ignores devices past its 16 slots. DEEPX v2.7.1 lacks these checks. |

Adapted to v2.7.1 on 2026-12-23:

- The driver uses DEEPX's old request queue protocol by default. DEEPX's own default picks the protocol by firmware capability and decides again after a recovery; here the automatic choice is made once per module load. The execution ioctls and the fast mapping refuse the new protocol.
- The late readiness watch and the `fw_v1_host` attribute hold a live PCI binding. Unloading stops both readiness workers and keeps them from being queued again.
- The two firmware waits in `--recover` end when the card is unplugged or another recovery starts, and leave the newer state alone.
- The readiness workers pause while the system is suspended.
- A link loss is also handled after a permanent failure; the card stays marked as failed.
- `dmaengine.h` declares two functions that Linux 7.4 moved to a private header.

Removed on 2026-12-23, because the DX-M1 build never used them: the `DEVICE=v3` build with its source files and register headers, build options for files that DEEPX doesn't publish, and DEEPX's own build and install scripts.
