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

Linux kernel driver for the DEEPX DX-M1, packaged for DKMS as `dxm1-open` 3.2.3.
It patches DEEPX's public [dx_rt_npu_linux_driver v2.7.0](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/tree/v2.7.0)
and builds the `dx_dma` and `dxrt_driver` modules. DEEPX's `libdxrt.so` keeps
working, and [dx-open-runtime](https://github.com/XylolabsInc/dx-open-runtime)
uses the extra execution ioctls.

## Quickstart

This repository patches DEEPX's v2.7.0 driver and installs it with DKMS, so
the modules are rebuilt when the kernel is upgraded. You need the card,
Linux 6.12 or newer and headers for the running kernel.

1. `sudo apt install dkms git build-essential "linux-headers-$(uname -r)" kmod psmisc pciutils` installs the build tools.
2. Stop every program that uses the card, clone the repository (`git clone --branch v0.1.3 --depth 1 https://github.com/XylolabsInc/dx-open-driver.git`) and run `sudo ./install.sh` in it. It fetches upstream v2.7.0, applies the patches, builds the modules while the old driver still runs, then switches over and loads the new ones. Other driver versions are listed and their sources kept; `./install.sh --dry-run` shows the list first, and `sudo ./install.sh --remove-old` deletes them. DEEPX's `dxrt-driver-dkms` is always taken out of DKMS, because it would replace the modules at the next boot.
3. `./install.sh --status` shows the kernel, the DKMS entry, the loaded modules and the device nodes.
4. Add the [udev rule](#device-permissions) below if normal users will open the card, then read the firmware version with `dx_open_rt --info` from [dx-open-runtime](https://github.com/XylolabsInc/dx-open-runtime).

At boot, Linux loads `dx_dma` for the card but not `dxrt_driver`. If `/dev/dxrt*`
is missing after a reboot, run `sudo modprobe dxrt_driver`. This line, which
DEEPX's own package also installs, makes it load every time:

```sh
echo 'softdep dx_dma post: dxrt_driver' | sudo tee /etc/modprobe.d/dx_dma.conf
```

Enclosures: [thunderbolt-linux/README.md](thunderbolt-linux/README.md). Patches and build variables: [driver/README.md](driver/README.md).

[docs/agent-quickstart.md](docs/agent-quickstart.md) has a prompt for coding agents, the host checks and the common failures.

## Device permissions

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

## Uninstall

```sh
sudo ./install.sh --uninstall
```

This deletes every `dxm1-open` version, after listing them.

To go back to an older version that `dkms status` still lists, as root:

```sh
old=3.2.2  # the version to go back to
rmmod dxrt_driver dx_dma
dkms uninstall dxm1-open/3.2.3 -k "$(uname -r)"
dkms install "dxm1-open/$old" -k "$(uname -r)"
dkms remove dxm1-open/3.2.3 --all
modprobe dxrt_driver
```

DKMS installs the newest version it knows at every boot. If `dkms status` lists
other versions newer than `$old`, take them out with `dkms remove` as well. Their
sources stay in `/usr/src`.

## Recover from `EIO`

When a firmware reply times out, the driver fences the card and every client
gets `EIO`. Stop all clients and run:

```sh
sudo "$(command -v dx_open_rt)" --recover
```

Don't reload `dxrt_driver` instead: that skips the DMA reset and firmware
reboot. See [recovery and reset](docs/recovery-and-reset.md).

## ABI versions

| dxm1-open | Execution ABI | dx-open-runtime |
| --- | --- | --- |
| 3.0.0 | 3 (`EXEC_SYNC`, `EXEC_BATCH`) | Synchronous |
| 3.1.0 | 3 (lower dispatch latency) | Synchronous |
| 3.2.2, 3.2.3 | 3 + ABI 4 (`FAST_CAPS_V2`, `EXEC_SUBMIT`/`EXEC_WAIT`, `EXEC_CHAIN`) | Synchronous `Session` by default; opt-in `--async-reap`, `Session::run_chain`, and `dx_uapi` probes |

## Documentation

[docs/README.md](docs/README.md) covers the ioctls and module parameters,
DMA buffers, recovery, test results and licensing. The
[dx-open-suite](https://github.com/XylolabsInc/dx-open-suite) repository
builds the driver together with the runtime and compiler.

## License

`driver/`: [GPL-2.0-only](LICENSE). `thunderbolt-linux/`: Apache-2.0. Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. Upstream attribution: [NOTICE](NOTICE).

## Trademarks

Independent community project; not affiliated with, endorsed by, or sponsored by DEEPX Co., Ltd. DEEPX and DX-M1 are trademarks or registered trademarks of DEEPX Co., Ltd.
