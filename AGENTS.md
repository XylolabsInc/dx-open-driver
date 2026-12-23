<!-- SPDX-License-Identifier: GPL-2.0-only
     Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. -->

# AGENTS.md

Guide for automated agents working in `dx-open-driver`.

## Repository map

- `install.sh`, `Makefile`: top-level one-command installer, status, build, and uninstall entry points.
- `driver/prepare.sh`, `driver/build.sh`, `driver/install.sh`, `driver/dkms.conf`: upstream `v2.7.0` patch staging (`DX_SOURCE` or automatic fetch), module build, and DKMS install.
- `driver/patches/`: ordered patch series applied with `git apply --whitespace=error-all`.
- `thunderbolt-linux/`: udev rules and hotplug verification scripts for Thunderbolt/USB4 enclosures.
- `docs/`: [interfaces.md](docs/interfaces.md), [dma-and-memory.md](docs/dma-and-memory.md), [recovery-and-reset.md](docs/recovery-and-reset.md), [testing.md](docs/testing.md).

## Standard commands

```sh
./install.sh --status                # read-only check (safe while jobs are running)
make build OUT=/tmp/dxm1-open-build  # compile check without reloading modules
make test                            # install.sh --status and --dry-run checks with stub dkms (no root, no card)
sudo ./install.sh                    # DKMS build, install, and modprobe dxrt_driver
sudo ./install.sh --uninstall        # unload and remove DKMS registration
```

## Operational rules

- Keep patches clean under `git apply --check --whitespace=error-all`.
- Check `fuser /dev/dxrt* /dev/dx_dma*` before unloading or reinstalling the driver; never interrupt an active NPU client.
- On device-wide `EIO` after a timeout, do not reload `dxrt_driver` with `rmmod`/`modprobe`; recover with `sudo dx_open_rt --recover` ([docs/recovery-and-reset.md](docs/recovery-and-reset.md)).
- Keep commits signed (`git commit -S`) and update the `driver` submodule pointer in `dx-open-suite` right after pushing `main`.
