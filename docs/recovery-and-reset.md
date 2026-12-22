<!-- SPDX-License-Identifier: GPL-2.0-only
     Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. -->

# Recovery and reset

## Session failure and device fence

A reply matching expected owner and ID retires its request even on bad status or channel: `fast_accept` returns `EPROTO`, marks that session failed (`EIO` on later calls; close and reopen), and leaves other clients intact. Delayed ISR copies of slot-polled replies drop ([patch 0007](../driver/patches/0007-dxm1-v32-no-lockout.patch)).

When retirement is uncertain (3 s per-reply timeout, queue-lock timeout, or enqueue-ACK timeout), the driver fences inference in `FW_HANG`. Closing an fd with an outstanding job drains accepted requests without refilling or copying outputs. The driver treats a fast handshake that reads all ones as PCI transport loss and returns `ENODEV`. The link worker can restore service after the link returns. [Patch 0010](../driver/patches/0010-dxm1-fix-high-queue-and-reset.patch)

Stop clients and run `--recover` before `IDENTIFY` (sends `DXRT_CMD_RECOVERY` first: resets DMA channels, reboots firmware, and re-enables queues):

```sh
sudo "$(command -v dx_open_rt)" --recover /dev/dxrt0
dx_open_rt --info
dx_open_rt --caps
```

`--recover` checks for other open fds, which depends on process visibility and can race a new open, so stop services first. Do not clear a fence by reloading `dxrt_driver` alone (skips DMA reset and firmware reboot).

On an existing PCI binding, link repair leaves `WAITING_USER`, `FW_HANG`, and `PERM_FAIL` fenced. Manual recovery must complete an endpoint secondary bus reset (SBR) or see a readable ready → booting → ready mailbox sequence around the firmware reboot command. A function-level reset (FLR) still needs the firmware reboot command. Failure leaves `WAITING_USER` or retains `PERM_FAIL` if recovery began there. A failed readiness probe after reboot can report `FW_HANG` or `PERM_FAIL`. With monitoring enabled the link worker can restore a failed DMA transport for the next manual attempt. With monitoring disabled a failed DMA reset keeps the transport available for retry when the link itself still works.

## Held memory

After a failed polled-DMA stop, the driver stamps a reset sequence and retains the window or quarantined registration. A later reset can reclaim the buffers after it confirms all channels are quiet. An unreadable channel keeps the buffers pinned until a reset can verify them or PCI remove quiesces the device. If every channel is unreadable, manual recovery fails before sending a firmware reboot. [Patch 0009](../driver/patches/0009-dxm1-v32-reclaim-hardening.patch), [patch 0010](../driver/patches/0010-dxm1-fix-high-queue-and-reset.patch)

## PCIe removal or link recovery

Every link-down notification advances the recovery epoch, discards software queue contents and pending responses, and wakes DMA, response and event waiters, including legacy EVENT readers on the PCI IRQ queue. On removal, the driver unpublishes the binding first and waits for active I/O to drain before freeing BAR and DMA state. An old fd keeps its old binding. Open a new fd after re-enumeration. [Patch 0001](../driver/patches/0001-dxm1-thunderbolt-usb4-resilience.patch), [patch 0010](../driver/patches/0010-dxm1-fix-high-queue-and-reset.patch)

PCI probe reports a fresh binding. Both a physical replug and a software remove/rescan can produce that event. Linux documents that sysfs removal leaves slot power alone. DEEPX’s public mailbox exposes readiness and PONG uptime, with no documented power-cycle identifier the driver can use at probe. A fresh binding therefore follows v0.1.1’s rules. It runs readiness checks after `FW_HANG` or `WAITING_USER` and preserves `PERM_FAIL`. A power cycle that leaves the same PCI binding uses the in-place link rules above. [Linux PCI sysfs](https://docs.kernel.org/PCI/sysfs-pci.html), [DEEPX mailbox and PONG fields](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/blob/v2.7.0/modules/include/dxrt_drv.h#L412-L477), [PONG definition](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/blob/v2.7.0/modules/include/dxrt_drv.h#L674-L695)

EVENT and EVENT_V2 sleep on an attached binding when there is no event, including while inference is fenced. EVENT_V2 rechecks its wait queue if another reader consumes the event first. Both commands return `ECANCELED` on detach or file termination, allowing libdxrt’s event thread to exit. On an attached card this avoids libdxrt’s immediate retry and dxrtd’s 100 ms error loop. [libdxrt 3.5.1](https://github.com/DEEPX-AI/dx_rt/blob/v3.5.1/lib/device_pool/acc_device_task_layer.cpp#L1228-L1271), [dxrtd 3.5.1](https://github.com/DEEPX-AI/dx_rt/blob/v3.5.1/lib/device_pool/device_dispatcher.cpp#L369-L406)
