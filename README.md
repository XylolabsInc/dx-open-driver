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

The `dxm1-open 3.2.2` DKMS patchset supports DEEPX DX-M1 over PCIe and
Thunderbolt/USB4. Use Linux with matching kernel headers, Bash, Git,
a C toolchain, GNU Make, DKMS, kmod and psmisc (`fuser`).

## Install and start

Stop active DX-M1 clients. The installer patches
[upstream v2.7.0](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/tree/v2.7.0),
replaces earlier DKMS registrations and loads `dxrt_driver`.

```sh
git clone https://github.com/XylolabsInc/dx-open-driver.git && cd dx-open-driver &&
sudo ./install.sh &&
./install.sh --status && test -c /dev/dxrt0
```

For an authorized [Thunderbolt enclosure](thunderbolt-linux/README.md), use
`sudo ./install.sh --thunderbolt` in the second step to include the udev rules.
The installer reuses local upstream sources or fetches the tag. For offline
installation, run `sudo env DX_SOURCE=/path/to/dx_rt_npu_linux_driver ./install.sh`.

On DX-M1 firmware 2.7.6, driver 3.1.0 had a median dispatch overhead of [71.7 µs per call](docs/testing.md#dispatch-latency) across eight LFM3-1.7B layer graphs with a 100 µs gap between calls.

[Hugging Face collection](https://huggingface.co/collections/Xylolabs/deepx-npu-6b1e5fb272765c22db796cf5) · [Xylolabs](https://xylolabs.com)

## Quickstart for agents

From the checkout on Linux, build both modules in a fresh directory without
root or a card. For an offline build, export `DX_SOURCE` pointing to v2.7.0 first.

```sh
out=$(mktemp -d) && bash driver/build.sh "$out" &&
  test -s "$out/dx_dma.ko" && test -s "$out/dxrt_driver.ko" && ./install.sh --status
```

Exit 0 means both modules built and the status check ran. Stop on any other exit.
`--status` also exits 0 without a card. Use `test -c /dev/dxrt0` to detect the
first device node (0 present, 1 absent). The driver has no simulator.

Before reinstalling, check existing nodes with
[`sudo -n fuser /dev/dxrt* /dev/dx_dma*`](https://man7.org/linux/man-pages/man1/fuser.1.html).
Stop if you see PIDs or errors. On an idle card, `sudo -n ./install.sh` installs
and loads the driver without prompting. Unknown installer options exit 2.

With [dx-open-runtime](https://github.com/XylolabsInc/dx-open-runtime)
installed, `dx_open_rt --info && dx_open_rt --caps && dx_open_rt --dma-test`
checks the live card. For `EIO` after a timeout, close all clients and run
[`sudo "$(command -v dx_open_rt)" --recover`](docs/recovery-and-reset.md). Keep the module loaded.

See [AGENTS.md](AGENTS.md), [build options](driver/README.md), the
[driver docs](docs/README.md) and the [full stack](https://github.com/XylolabsInc/dx-open-suite).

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
