<!-- SPDX-License-Identifier: GPL-2.0-only
     Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. -->

# Recovery and reset

## Session failure and device fence

| What you see | What to do |
| --- | --- |
| `EPROTO` once, then `EIO` on the same file | Only that session failed: close it and open a new one |
| `EIO` for every client | A reply, a queue lock or an acknowledgment timed out and the driver has fenced the card: recover it |

Stop all clients and services, then:

```sh
sudo "$(command -v dx_open_rt)" --recover /dev/dxrt0
dx_open_rt --info
dx_open_rt --caps
```

Run `--recover` before anything else. Don't reload `dxrt_driver` instead: that skips the DMA reset and the firmware restart.

The driver waits up to `fw_reboot_ready_timeout_ms` (30,000) for the firmware after `--recover`, a firmware update or a CPU reset. If `--recover` itself times out, run it again. `dlmsg_ready_timeout_ms` is the general wait for the firmware's mailbox. Unloading `dxrt_driver` can take about 30 seconds while the firmware restarts.

## Held memory

After a DMA transfer that could not be stopped, the driver keeps its memory until a later reset has found all channels idle, or until the card is removed.

## PCIe removal or link recovery

When the card is removed, waiting calls return and open files stay tied to the old device: close them and open the device again when it is back. Before that, check that `recovery/link_state` says `ready`, or run [verify-thunderbolt-hotplug.sh](../thunderbolt-linux/README.md#verify). We have not tried unplugging during a transfer, or suspend.
