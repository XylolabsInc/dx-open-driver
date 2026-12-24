<!-- SPDX-License-Identifier: GPL-2.0-only
     Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. -->

# AGENTS.md

Guide for automated agents working in `dx-open-driver`.

## Repository map

- `install.sh`, `Makefile`: top-level one-command installer, status, build, and uninstall entry points.
- `driver/modules/`: the driver source. `pci_deepx/` builds `dx_dma`, `rt/` builds `dxrt_driver`, `include/` is shared ([driver/README.md](driver/README.md)).
- `driver/prepare.sh`, `driver/build.sh`, `driver/install.sh`, `driver/dkms.conf`: copy of the source for DKMS, module build, and DKMS install. No script uses the network.
- `tests/`: installer checks with a stub `dkms`, and driver functions run against kernel and PCI stubs.
- `thunderbolt-linux/`: udev rules and hotplug verification scripts for Thunderbolt/USB4 enclosures.
- `docs/`: [interfaces.md](docs/interfaces.md), [dma-and-memory.md](docs/dma-and-memory.md), [recovery-and-reset.md](docs/recovery-and-reset.md), [testing.md](docs/testing.md).

## Standard commands

```sh
./install.sh --status                # read-only check (safe while jobs are running)
make build OUT=/tmp/dxm1-open-build  # compile check without reloading modules
make test                            # version lines, source copy, install.sh --status and --dry-run (no root, no card)
make test-driver                     # driver functions against kernel and PCI stubs (no root, no card)
sudo ./install.sh                    # DKMS build, install, and modprobe dxrt_driver
sudo ./install.sh --uninstall        # unload and remove DKMS registration
```

## Operational rules

- Leave the SPDX and copyright lines of `driver/modules/` as they are. In a file that is still unchanged from DEEPX, add a line that says who changed it and when, and add the change to [docs/changes-from-upstream.md](docs/changes-from-upstream.md).
- A new version goes into `driver/dkms.conf`, `driver/install.sh`, `driver/release.ver` and `driver/modules/pci_deepx/release.ver` (`make test` compares them), and into the text of `install.sh`, `tests/install-status.sh`, `thunderbolt-linux/` and the docs: `git grep` the old number.
- Check `fuser /dev/dxrt* /dev/dx_dma*` before unloading or reinstalling the driver; never interrupt an active NPU client.
- With Secure Boot on (`mokutil --sb-state`), [enroll the DKMS key](README.md#secure-boot) before `sudo ./install.sh`. Otherwise the installer unloads the old driver and the new one can't load.
- On device-wide `EIO` after a timeout, do not reload `dxrt_driver` with `rmmod`/`modprobe`; recover with `sudo dx_open_rt --recover` ([docs/recovery-and-reset.md](docs/recovery-and-reset.md)).
- Keep commits signed (`git commit -S`) and update the `driver` submodule pointer in `dx-open-suite` right after pushing `main`.
