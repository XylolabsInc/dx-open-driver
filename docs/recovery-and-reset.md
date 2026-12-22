<!-- SPDX-License-Identifier: GPL-2.0-only
     Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. -->

# Recovery and reset

## Session failure and device fence

A reply matching expected owner and ID retires its request even on bad status or channel: `fast_accept` returns `EPROTO`, marks that session failed (`EIO` on later calls; close and reopen), and leaves other clients intact. Delayed ISR copies of slot-polled replies drop ([patch 0007](../driver/patches/0007-dxm1-v32-no-lockout.patch)).

When retirement is uncertain (3 s per-reply timeout, queue-lock timeout, or enqueue-ACK timeout), the driver fences the device (`EIO` for all clients). Closing an fd with an outstanding job drains accepted requests without refilling or D2H; missing retirement still requires recovery ([patch 0004](../driver/patches/0004-dxm1-v32-window-async-pdma.patch), [patch 0007](../driver/patches/0007-dxm1-v32-no-lockout.patch)).

Stop clients and run `--recover` before `IDENTIFY` (sends `DXRT_CMD_RECOVERY` first: resets DMA channels, reboots firmware, and re-enables queues):

```sh
sudo "$(command -v dx_open_rt)" --recover /dev/dxrt0
dx_open_rt --info
dx_open_rt --caps
```

`--recover` checks for other open fds, which depends on process visibility and can race a new open, so stop services first. Do not clear a fence by reloading `dxrt_driver` alone (skips DMA reset and firmware reboot).

After a firmware reboot, the driver waits up to 30 s for the mailbox to return. A readiness timeout can start a further 120 s watch for the same recovery. A late return must pass PING before the driver clears the fence. The driver also gives stable-check up to 1 s to acknowledge while holding the mailbox lock and logs a warning if the ACK times out. After recovery, close any old fast session and open a fresh one.

## Held memory

After a failed polled-DMA stop, the driver stamps a reset sequence and retains the window or quarantined registration. Reclaim runs only after a reset starting later than that sequence confirms all channels idle (all-ones status never counts as idle) or resets the endpoint, or on PCI remove once quiesced. A transfer interrupted by the current reset waits for the next reset ([patch 0008](../driver/patches/0008-dxm1-v32-free-held-dma.patch), [patch 0009](../driver/patches/0009-dxm1-v32-reclaim-hardening.patch)).

## PCIe removal or link recovery

[Patch 0001](../driver/patches/0001-dxm1-thunderbolt-usb4-resilience.patch) separates binding-identity lifetime from live hardware access. On remove it unpublishes the device, stops the health worker, blocks new I/O, and wakes waiters before freeing BAR and DMA state; existing fds keep their old identity and clients must reopen after re-enumeration. While the link is inaccessible, software drains without MMIO. Recoverable link loss reloads saved PCI config and clears deferred fast queue ACKs under queue mutexes ([patch 0009](../driver/patches/0009-dxm1-v32-reclaim-hardening.patch)).

Check `recovery/link_state`, PCI enumeration, BARs, and MSI before resuming I/O, or run [verify-thunderbolt-hotplug.sh](../thunderbolt-linux/README.md#verify) for idle reconnects. Physical removal during DMA and suspend/resume remain open on hardware.
