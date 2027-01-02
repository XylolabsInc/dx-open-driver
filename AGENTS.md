<!-- SPDX-License-Identifier: GPL-2.0-only
     Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. -->

# AGENTS.md

Guide for automated agents working in `dx-open-driver`.

## Repository map

- `install.sh`, `Makefile`: top-level one-command installer, status, build, and uninstall entry points.
- `driver/modules/`: the driver source. `pci_deepx/` builds `dx_dma`, `rt/` builds `dxrt_driver`, `include/` is shared ([docs/agent-quickstart.md](docs/agent-quickstart.md)).
- `driver/prepare.sh`, `driver/build.sh`, `driver/install.sh`, `driver/dkms.conf`: copy of the source for DKMS, module build, and DKMS install. No script uses the network.
- `tests/`: installer checks with a stub `dkms`, and driver functions run against kernel and PCI stubs.
- `thunderbolt-linux/`: udev rules and hotplug verification scripts for Thunderbolt/USB4 enclosures.
- `docs/`: [agent-quickstart.md](docs/agent-quickstart.md). Driver interfaces, DMA/memory, Thunderbolt/USB4, testing, and upstream changes live in [xylo-npu-runtime/docs/device-interface.md](https://github.com/XylolabsInc/xylo-npu-runtime/blob/main/docs/device-interface.md); recovery and reset live in [xylo-npu-runtime/docs/troubleshooting.md](https://github.com/XylolabsInc/xylo-npu-runtime/blob/main/docs/troubleshooting.md).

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

- Leave the SPDX and copyright lines of `driver/modules/` as they are. In a file that is still unchanged from DEEPX, add a line that says who changed it and when, and add the change to [changes from upstream](https://github.com/XylolabsInc/xylo-npu-runtime/blob/main/docs/device-interface.md#changes-from-upstream-dx-m1-driver).
- A new version goes into `driver/dkms.conf`, `driver/install.sh`, `driver/release.ver` and `driver/modules/pci_deepx/release.ver` (`make test` compares them), and into the text of `install.sh`, `tests/install-status.sh`, `thunderbolt-linux/` and the docs: `git grep` the old number.
- Check `fuser /dev/dxrt* /dev/dx_dma*` before unloading or reinstalling the driver; never interrupt an active NPU client.
- With Secure Boot on (`mokutil --sb-state`), [enroll the DKMS key](https://github.com/XylolabsInc/xylo-npu-runtime/blob/main/docs/device-interface.md#secure-boot) before `sudo ./install.sh`. Otherwise the installer unloads the old driver and the new one can't load.
- On device-wide `EIO` after a timeout, do not reload `dxrt_driver` with `rmmod`/`modprobe`; recover with `sudo dx_open_rt --recover` ([troubleshooting](https://github.com/XylolabsInc/xylo-npu-runtime/blob/main/docs/troubleshooting.md#session-failure-and-device-fence)).
- Keep commits signed (`git commit -S`) and update the `driver` submodule pointer in `dx-open-suite` right after pushing `main`.
