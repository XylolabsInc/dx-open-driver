<!-- SPDX-License-Identifier: GPL-2.0-only
     Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. -->

# `dxm1-open` 3.2.3 patches and build

To install the driver, follow the [repository README](../README.md#slowstart-for-humans).

`patches/` holds our changes to [DEEPX's driver v2.7.0](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/tree/v2.7.0), applied in order ([what each does](../docs/changes-from-upstream.md)). `DXRT_IOCTL_MESSAGE` (`0x40184400`) is unchanged, so `libdxrt.so` still works.

## Scripts

| Script | What it does |
| --- | --- |
| `prepare.sh OUT` | Copies the upstream `modules/` tree into an empty `OUT` and applies every patch with `git apply --whitespace=error-all` |
| `build.sh OUT [KERNEL_RELEASE]` | Runs `prepare.sh`, builds against `/lib/modules/KERNEL_RELEASE/build` (default: running kernel) and copies `dx_dma.ko` and `dxrt_driver.ko` into `OUT` |
| `install.sh` | Run as root through the top-level `install.sh`. Lists other `dxm1-open` and `dxrt-driver-dkms` versions and keeps their sources (`--remove-old` deletes them, `--dry-run` only prints the plan). Puts the patched tree in `/usr/src/dxm1-open-3.2.3`, runs `dkms add` and `build` while the old driver still runs, then unloads it, runs `dkms install` and loads `dxrt_driver` |

`prepare.sh` finds the upstream source in this order:

1. `DX_SOURCE`, if set.
2. `/usr/src/dxrt-driver-dkms-2.7.0-2`, left by DEEPX's own DKMS package.
3. A shallow clone of `DX_UPSTREAM_URL` at `DX_UPSTREAM_TAG` (defaults: the DEEPX repository and `v2.7.0`). Set `DX_AUTO_FETCH=0` to turn this off.

`build.sh` runs `make` with `-j4`; set `JOBS` to change that. The DKMS entry
([dkms.conf](dkms.conf)) sets `AUTOINSTALL="yes"`, so DKMS rebuilds the
modules when a new kernel is installed.

License: [LICENSE](../LICENSE) (GPL-2.0-only), [NOTICE](../NOTICE).
