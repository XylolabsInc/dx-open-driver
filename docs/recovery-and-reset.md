<!-- SPDX-License-Identifier: GPL-2.0-only -->

# Recovery and reset

## Session failure and device fence

The fast path tracks accepted requests until their matching replies retire. A reply with the expected owner and ID can retire the request even if its channel or status is wrong. The driver returns `EPROTO` and marks that session failed. A later call on that file returns `EIO`. Close it and open a fresh session. A delayed interrupt copy of an already retired slot-polled reply is discarded. These cases are handled in `fast_accept` and the close path. [Reply and close changes](../driver/patches/0007-dxm1-v32-no-lockout.patch)

When a request can still be active, the driver fences the device. The fast code allows three seconds for each expected reply and also fences on relevant queue-lock or enqueue-ACK timeouts. All clients then fail with `EIO`. Closing an outstanding job drains accepted requests without refilling the batch or writing output to userspace. Missing retirement is grounds for recovery even when the application has already exited. [Fast job code](../driver/patches/0004-dxm1-v32-window-async-pdma.patch) and [timeout update](../driver/patches/0007-dxm1-v32-no-lockout.patch)

Stop clients and run the runtime's recovery command from an account that can inspect processes and open the node. It issues `DXRT_CMD_RECOVERY` before trying `IDENTIFY`, because the normal identify path may be fenced. The driver resets DMA channels, reboots firmware and re-enables queues. Allow `IDENTIFY` to succeed before starting a known-good inference in a fresh session.

```sh
sudo dx_open_rt --recover /dev/dxrt0
dx_open_rt --info
dx_open_rt --caps
```

The tool checks for other open files before recovery. That check depends on process visibility and can race a new open, so stop services holding the device before running it. A `dxrt_driver` reload alone can clear the software fence without resetting DMA or rebooting firmware. Use the recovery command on a fenced, present device. [Recovery contract](../driver/README.md#execution-abi-4-extensions)

## Held memory

The stop path tries to stop an incomplete polled block before releasing ownership. The driver records a reset sequence after an unsuccessful stop. A reset can reclaim that memory only if it begins after the recorded sequence and establishes idle channels or successfully resets the endpoint. A transfer interrupted by the current reset needs a later reset for reclaim. An all-ones status read leaves reclaim pending. The PCI removal path releases the remaining held allocations once the binding is quiesced. [Reset sequencing](../driver/patches/0008-dxm1-v32-free-held-dma.patch) and [channel status validation](../driver/patches/0009-dxm1-v32-reclaim-hardening.patch)

## PCIe removal or link recovery

Patch 0001 separates the lifetime of the binding identity from access to live hardware. On remove it unpublishes the device, stops the health worker, blocks new I/O, and wakes waiters before freeing BAR and DMA resources. Existing descriptors retain their old identity. Re-enumeration requires reopening the new device node. While the link is inaccessible, the code drains software work without trying unsafe MMIO. For recoverable link loss it reloads saved PCI configuration and checks readiness before admitting I/O. Patch 0009 clears deferred fast queue ACKs under the queue mutexes in the readiness worker. [PCIe lifetime code](../driver/patches/0001-dxm1-thunderbolt-usb4-resilience.patch) and [ACK cleanup](../driver/patches/0009-dxm1-v32-reclaim-hardening.patch)

Inspect `recovery/link_state`, PCI enumeration, BAR assignment and MSI before deciding whether a device is ready. Use the [enclosure verifier](../thunderbolt-linux/README.md#verify) for an idle reconnect. Physical enclosure removal during DMA and suspend/resume remain open hardware checks.
