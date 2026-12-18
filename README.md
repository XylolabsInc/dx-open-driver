<!-- SPDX-License-Identifier: GPL-2.0-only
     Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. -->

# dx-open-driver

`dxm1-open 3.2.2` DKMS patchset for the DEEPX DX-M1 Linux driver (`dx_dma`, `dxrt_driver`, based on [dx_rt_npu_linux_driver v2.7.0](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/tree/v2.7.0)) over PCIe and Thunderbolt/USB4. `DXRT_IOCTL_MESSAGE` stays intact for `libdxrt.so` clients; new execution ioctls serve [dx-open-runtime](https://github.com/XylolabsInc/dx-open-runtime).

## Install

Requires kernel headers, `dkms`, `git`, and `make`. Stop DX-M1 clients first.

```sh
git clone --branch v2.7.0 https://github.com/DEEPX-AI/dx_rt_npu_linux_driver.git
git clone https://github.com/XylolabsInc/dx-open-driver.git
cd dx-open-driver
sudo env DX_SOURCE="$PWD/../dx_rt_npu_linux_driver" bash driver/install.sh
dkms status -m dxm1-open
```

See [driver/README.md](driver/README.md) for install and build options, [thunderbolt-linux/README.md](thunderbolt-linux/README.md) for Thunderbolt/USB4 udev setup, [docs/README.md](docs/README.md) for ABI, DMA, and tuning docs, and [dx-open-suite](https://github.com/XylolabsInc/dx-open-suite) for the combined driver, runtime, and compiler stack.

## ABI compatibility

| dxm1-open | Execution ABI | dx-open-runtime |
| --- | --- | --- |
| 3.0.0 | 3 (`EXEC_SYNC`, `EXEC_BATCH`) | Synchronous |
| 3.1.0 | 3 (lower dispatch latency) | Synchronous |
| 3.2.2 | 3 + ABI 4 (`FAST_CAPS_V2`, `EXEC_SUBMIT`/`EXEC_WAIT`, `EXEC_CHAIN`) | Synchronous `Session` by default; opt-in `--async-reap`, `Session::run_chain`, and `dx_uapi` probes |

## License

`driver/`: [GPL-2.0-only](LICENSE). `thunderbolt-linux/`: Apache-2.0. Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. Upstream attribution: [NOTICE](NOTICE).

## Trademarks

Independent community project; not affiliated with, endorsed by, or sponsored by DEEPX Co., Ltd. DEEPX and DX-M1 are trademarks or registered trademarks of DEEPX Co., Ltd.
