<!-- SPDX-License-Identifier: GPL-2.0-only
     Copyright (c) 2026 Jiyong Youn (Xylolabs Inc.) -->

# dx-open-driver

`dxm1-open 3.2.2` is a DKMS patch set for the DEEPX DX-M1 NPU on Linux, over PCIe or in a Thunderbolt/USB4 M.2 enclosure. It patches the `dx_dma` and `dxrt_driver` modules of [dx_rt_npu_linux_driver v2.7.0](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/tree/v2.7.0) and keeps the stock `DXRT_IOCTL_MESSAGE` interface, so existing `libdxrt.so` clients still work.

The userspace runtime that uses the new execution ioctls is [dx-open-runtime](https://github.com/XylolabsInc/dx-open-runtime).

## Install

You need kernel headers, `dkms`, `git`, `make` and an unpatched v2.7.0 driver tree. Close all DX-M1 clients first.

```sh
git clone --branch v2.7.0 https://github.com/DEEPX-AI/dx_rt_npu_linux_driver.git
git clone https://github.com/XylolabsInc/dx-open-driver.git
cd dx-open-driver
sudo env DX_SOURCE="$PWD/../dx_rt_npu_linux_driver" bash driver/install.sh
dkms status -m dxm1-open
```

`install.sh` removes any older `dxrt-driver-dkms` or `dxm1-open` DKMS entry, installs `dxm1-open 3.2.2` and loads `dxrt_driver`. Without `DX_SOURCE` it reads the stock package source in `/usr/src/dxrt-driver-dkms-2.7.0-2`.

[driver/README.md](driver/README.md) covers uninstalling, building without installing, the execution ABI and the dispatch tuning parameters. For a Thunderbolt or USB4 enclosure, also run the udev and `boltctl` setup in [thunderbolt-linux](thunderbolt-linux/README.md).

## Runtime compatibility

| dxm1-open | Execution ABI | dx-open-runtime |
| --- | --- | --- |
| 3.0.0 | 3: `EXEC_SYNC`, `EXEC_BATCH` | Synchronous execution |
| 3.1.0 | 3, with lower dispatch latency | Synchronous execution |
| 3.2.2 | 3 plus the ABI 4 extensions: `FAST_CAPS_V2`, `EXEC_SUBMIT`/`EXEC_WAIT`, `EXEC_CHAIN` | All features, including asynchronous submit |

`FAST_CAPS` reports version 3 on every release, so clients built for 3.0.0 keep working on 3.2.2.

## License

Everything under `driver/` is GPL-2.0-only ([LICENSE](LICENSE)). The Thunderbolt scripts and udev rule under `thunderbolt-linux/` are Apache-2.0. Upstream source and copyright details are in [NOTICE](NOTICE).

## Trademarks

Independent community project; not affiliated with, endorsed by, or sponsored by DEEPX Co., Ltd. DEEPX and DX-M1 are trademarks or registered trademarks of DEEPX Co., Ltd.
