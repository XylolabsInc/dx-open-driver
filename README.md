<!-- SPDX-License-Identifier: GPL-2.0-only
     Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. -->

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="https://raw.githubusercontent.com/XylolabsInc/dx-open-runtime/main/assets/xylolabs-lockup-dark.svg">
    <img src="https://raw.githubusercontent.com/XylolabsInc/dx-open-runtime/main/assets/xylolabs-lockup.svg" alt="Xylolabs" width="320">
  </picture>
</p>

<h1 align="center">dx-open-driver: Linux driver for the DEEPX DX-M1 NPU</h1>

<p align="center">
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-GPL--2.0--only-555555" alt="GPL-2.0-only license"></a>
  <img src="https://img.shields.io/badge/language-Shell-007ec6" alt="Language Shell">
  <a href="https://huggingface.co/collections/Xylolabs/deepx-npu-6b1e5fb272765c22db796cf5"><img src="https://img.shields.io/badge/Hugging%20Face-collection-ffbf00" alt="Hugging Face collection"></a>
  <a href="docs/README.md"><img src="https://img.shields.io/badge/docs-read-007ec6" alt="Documentation"></a>
</p>

Linux kernel driver for the DEEPX DX-M1, packaged for DKMS as `dxm1-open` 3.2.2.
It patches DEEPX's public [dx_rt_npu_linux_driver v2.7.0](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/tree/v2.7.0)
and builds the `dx_dma` and `dxrt_driver` modules. DEEPX's `libdxrt.so` keeps
working, and [dx-open-runtime](https://github.com/XylolabsInc/dx-open-runtime)
uses the extra execution ioctls.

## Requirements

- A DX-M1 card (PCI ID `1ff4:0100`) in a PCIe slot or in a Thunderbolt 3/4 or
  USB4 enclosure. We test with firmware 2.7.6.
- Linux 6.12 or newer, with headers for the running kernel. We test on
  Ubuntu 26.04.1 (Linux 7.0.0-48-generic).
- `dkms`, `git`, `make`, `gcc`, kmod and psmisc (`fuser`).

On Ubuntu:

```sh
sudo apt install dkms git build-essential "linux-headers-$(uname -r)" kmod psmisc
```

## Install

Stop every program that uses the card, then run:

```sh
git clone https://github.com/XylolabsInc/dx-open-driver.git
cd dx-open-driver
sudo ./install.sh
./install.sh --status
```

`install.sh` fetches upstream v2.7.0 with `git`, applies the patches in
`driver/patches/`, installs `dxm1-open` 3.2.2 and loads `dxrt_driver`. It
first removes any older `dxm1-open` or `dxrt-driver-dkms` (DEEPX's own
package) DKMS entry along with its `/usr/src` tree. When `fuser` is installed,
it exits without changes if a process holds `/dev/dxrt*` or `/dev/dx_dma*`.
`--status` needs no root and prints the kernel, the DKMS entry, the loaded
modules and the device nodes.

On a host without network access, point `DX_SOURCE` at a v2.7.0 checkout:

```sh
sudo env DX_SOURCE=/path/to/dx_rt_npu_linux_driver ./install.sh
```

For a Thunderbolt or USB4 enclosure, follow
[thunderbolt-linux/README.md](thunderbolt-linux/README.md) instead.

### Device permissions

The device nodes are created with mode `0660` and owner `root`, so other users
need a udev rule. This one gives the `dxnpu` group access:

```sh
sudo groupadd -f --system dxnpu
sudo usermod -aG dxnpu "$USER"
sudo tee /etc/udev/rules.d/99-dxm1.rules >/dev/null <<'EOF'
SUBSYSTEM=="dxrt", KERNEL=="dxrt[0-9]*", GROUP:="dxnpu", MODE:="0660"
SUBSYSTEM=="dx_dma", KERNEL=="dx_dma[0-9]*", GROUP:="dxnpu", MODE:="0660"
EOF
sudo udevadm control --reload-rules
sudo udevadm trigger --action=change --subsystem-match=dxrt
sudo udevadm trigger --action=change --subsystem-match=dx_dma
```

Log in again for the new group to apply.

## Check the card

With [dx-open-runtime](https://github.com/XylolabsInc/dx-open-runtime) installed:

```sh
dx_open_rt --info
dx_open_rt --caps
dx_open_rt --dma-test
```

`--info` prints the firmware version and device memory, `--caps` prints the
execution ABI and its limits, and `--dma-test` writes 4 MiB to the card and
reads it back. Run them only while nothing else uses the card.

## Build without installing

This needs kernel headers but no root and no card. Like `install.sh`, it
clones v2.7.0 with `git` unless `DX_SOURCE` is set:

```sh
make build OUT=/tmp/dxm1-open-build
```

It writes `dx_dma.ko` and `dxrt_driver.ko` to `OUT`. To build for another
installed kernel, pass its release to `bash driver/build.sh OUT KERNEL_RELEASE`
with an empty `OUT`. [driver/README.md](driver/README.md) lists the patches
and build variables.

## Uninstall

```sh
sudo ./install.sh --uninstall
```

## Recover from `EIO`

When a firmware reply times out, the driver fences the card and every client
gets `EIO`. Stop all clients and run:

```sh
sudo "$(command -v dx_open_rt)" --recover
```

Don't reload `dxrt_driver` instead: that skips the DMA reset and firmware
reboot. See [recovery and reset](docs/recovery-and-reset.md).

## Quickstart for agents

On Linux 6.12 or newer with kernel headers, `git` and network access (or
`DX_SOURCE` set to a v2.7.0 checkout), this builds both modules without root
or a card and runs the read-only status check:

```sh
out=$(mktemp -d)
bash driver/build.sh "$out"
test -s "$out/dx_dma.ko" && test -s "$out/dxrt_driver.ko"
./install.sh --status
```

Each step exits 0 on success. `--status` also exits 0 when no card is present,
and `test -c /dev/dxrt0` tells whether the first device node exists. Before
`sudo ./install.sh` on a live host, run `sudo fuser /dev/dxrt* /dev/dx_dma*`
and stop if it prints a PID (without `sudo`, `fuser` misses other users'
processes). `install.sh` exits 1 when it needs root or finds an
active client, and 2 on an unknown option.

## ABI versions

| dxm1-open | Execution ABI | dx-open-runtime |
| --- | --- | --- |
| 3.0.0 | 3 (`EXEC_SYNC`, `EXEC_BATCH`) | Synchronous |
| 3.1.0 | 3 (lower dispatch latency) | Synchronous |
| 3.2.2 | 3 + ABI 4 (`FAST_CAPS_V2`, `EXEC_SUBMIT`/`EXEC_WAIT`, `EXEC_CHAIN`) | Synchronous `Session` by default; opt-in `--async-reap`, `Session::run_chain`, and `dx_uapi` probes |

## Documentation

[docs/README.md](docs/README.md) covers the ioctls and module parameters,
DMA buffers, recovery, test results and licensing. The
[dx-open-suite](https://github.com/XylolabsInc/dx-open-suite) repository
builds the driver together with the runtime and compiler.

## License

`driver/`: [GPL-2.0-only](LICENSE). `thunderbolt-linux/`: Apache-2.0. Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. Upstream attribution: [NOTICE](NOTICE).

## Trademarks

Independent community project; not affiliated with, endorsed by, or sponsored by DEEPX Co., Ltd. DEEPX and DX-M1 are trademarks or registered trademarks of DEEPX Co., Ltd.
