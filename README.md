<!-- SPDX-License-Identifier: GPL-2.0-only
     Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. -->

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="https://raw.githubusercontent.com/XylolabsInc/dx-open-runtime/main/assets/xylolabs-lockup-dark.svg">
    <img src="https://raw.githubusercontent.com/XylolabsInc/dx-open-runtime/main/assets/xylolabs-lockup.svg" alt="Xylolabs" width="320">
  </picture>
</p>

<h1 align="center">dx-open-driver</h1>

<p align="center">
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-GPL--2.0--only-555555" alt="GPL-2.0-only license"></a>
  <img src="https://img.shields.io/badge/language-Shell-007ec6" alt="Language Shell">
  <a href="https://huggingface.co/collections/Xylolabs/deepx-npu-6b1e5fb272765c22db796cf5"><img src="https://img.shields.io/badge/Hugging%20Face-collection-ffbf00" alt="Hugging Face collection"></a>
  <a href="docs/README.md"><img src="https://img.shields.io/badge/docs-read-007ec6" alt="Documentation"></a>
</p>

This DKMS patchset (`dxm1-open 3.2.2`) supports DEEPX DX-M1 over PCIe and Thunderbolt/USB4. Clone and install in one command (upstream [dx_rt_npu_linux_driver v2.7.0](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/tree/v2.7.0) is fetched automatically when `DX_SOURCE` is unset):

```sh
git clone https://github.com/XylolabsInc/dx-open-driver.git && cd dx-open-driver
sudo ./install.sh
```

On DX-M1 firmware 2.7.6, driver 3.1.0 had a median dispatch overhead of [71.7 µs per call](docs/testing.md#dispatch-latency) across eight LFM3-1.7B layer graphs with a 100 µs gap between calls.

[Hugging Face collection](https://huggingface.co/collections/Xylolabs/deepx-npu-6b1e5fb272765c22db796cf5) · [Xylolabs](https://xylolabs.com)

## Install and start

Requires Linux kernel headers, `dkms`, `git`, and `make`. Stop active DX-M1 clients first.

```sh
sudo ./install.sh                     # DKMS build, install, depmod, and modprobe dxrt_driver
sudo ./install.sh --thunderbolt       # also install Thunderbolt/USB4 hotplug udev rules
./install.sh --status                 # check DKMS, loaded modules, and /dev/dxrt*
```

For offline or airgapped hosts, point `DX_SOURCE` at a local `v2.7.0` checkout:

```sh
sudo env DX_SOURCE=/path/to/dx_rt_npu_linux_driver ./install.sh
```

See [driver/README.md](driver/README.md) for build options, [thunderbolt-linux/README.md](thunderbolt-linux/README.md) for Thunderbolt/USB4 setup, [docs/README.md](docs/README.md) for ABI, DMA, and tuning docs, and [dx-open-suite](https://github.com/XylolabsInc/dx-open-suite) for the full driver, runtime, and compiler stack.

## ABI compatibility

| dxm1-open | Execution ABI | dx-open-runtime |
| --- | --- | --- |
| 3.0.0 | 3 (`EXEC_SYNC`, `EXEC_BATCH`) | Synchronous |
| 3.1.0 | 3 (lower dispatch latency) | Synchronous |
| 3.2.2 | 3 + ABI 4 (`FAST_CAPS_V2`, `EXEC_SUBMIT`/`EXEC_WAIT`, `EXEC_CHAIN`) | Synchronous `Session` by default; opt-in `--async-reap`, `Session::run_chain`, and `dx_uapi` probes |

## Quickstart for Agents

Non-interactive health check, build check, and install sequence (see [AGENTS.md](AGENTS.md)):

```sh
# 1. Read-only status check (no root required)
./install.sh --status
fuser /dev/dxrt* /dev/dx_dma* 2>/dev/null || echo "idle"

# 2. Out-of-tree compile check without touching loaded modules
make build OUT=/tmp/dxm1-open-build

# 3. Full DKMS install and load (only when no client holds /dev/dxrt*)
sudo ./install.sh
```

- Check `fuser /dev/dxrt* /dev/dx_dma*` before running `install.sh` or `uninstall`.
- If a running device returns `EIO` after a timeout, do not run `rmmod`/`modprobe`; close clients and run `sudo dx_open_rt --recover` from [dx-open-runtime](https://github.com/XylolabsInc/dx-open-runtime) (see [docs/recovery-and-reset.md](docs/recovery-and-reset.md)).
- Verify loaded ABI and DMA after install with `dx_open_rt --info && dx_open_rt --caps && dx_open_rt --dma-test`.

## License

`driver/`: [GPL-2.0-only](LICENSE). `thunderbolt-linux/`: Apache-2.0. Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. Upstream attribution: [NOTICE](NOTICE).

## Trademarks

Independent community project; not affiliated with, endorsed by, or sponsored by DEEPX Co., Ltd. DEEPX and DX-M1 are trademarks or registered trademarks of DEEPX Co., Ltd.
