<!-- SPDX-License-Identifier: GPL-2.0-only
     Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. -->

# `dxm1-open` 3.3.0 source and build

To install the driver, follow the [repository README](../README.md#slowstart-for-humans).

## Source

| Path | Contents |
| --- | --- |
| `modules/pci_deepx/` | `dx_dma`: PCI probe, BAR mapping, eDMA channels, and `/dev/dx_dma*` in a debug build |
| `modules/rt/` | `dxrt_driver`: `/dev/dxrt*`, requests to the firmware, recovery, the execution ioctls (`dxrt_fast.inc`) |
| `modules/include/` | Headers used by both modules, with the ioctl headers `dxrt_drv.h` and `dx_fast.h` |
| `dkms.conf`, `release.ver`, `modules/pci_deepx/release.ver` | Package and module version. `make test` checks that they agree |
| `LICENSE`, `COPYING` | DEEPX's license files |

The code is based on [DEEPX-AI/dx_rt_npu_linux_driver v2.7.1](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/tree/v2.7.1).
`DXRT_IOCTL_MESSAGE` (`0x40184400`) is unchanged, so `libdxrt.so` should keep working.
[docs/changes-from-upstream.md](../docs/changes-from-upstream.md) lists our changes.

## Scripts

| Script | What it does |
| --- | --- |
| `prepare.sh OUT` | Copies the source, `dkms.conf` and the license files into an empty `OUT`, without build output |
| `build.sh OUT [KERNEL_RELEASE]` | Runs `prepare.sh`, builds against `/lib/modules/KERNEL_RELEASE/build` (default: running kernel) and copies `dx_dma.ko` and `dxrt_driver.ko` into `OUT` |
| `install.sh` | Run as root through the top-level `install.sh`. Lists other `dxm1-open` and `dxrt-driver-dkms` versions and keeps their sources (`--remove-old` deletes them, `--dry-run` only prints the plan). Puts the source in `/usr/src/dxm1-open-3.3.0`, runs `dkms add` and `build` while the old driver still runs, then unloads it, runs `dkms install`, loads `dxrt_driver` and writes `/etc/modprobe.d/dx_dma.conf` if it is missing, so that `dxrt_driver` loads at boot |

None of them uses the network. `build.sh` runs `make` with `-j4`; set `JOBS`
to change that. [dkms.conf](dkms.conf) sets `AUTOINSTALL="yes"`, so DKMS
rebuilds the modules when a new kernel is installed.

License: [LICENSE](../LICENSE) (GPL-2.0-only), [NOTICE](../NOTICE).
