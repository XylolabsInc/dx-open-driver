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

## Quickstart for humans

You need a DX-M1, Linux 6.12 or newer (check with `uname -r`) and root. Stop every program that uses the card first. On Ubuntu or Debian:

```sh
sudo apt install -y dkms git build-essential "linux-headers-$(uname -r)" kmod psmisc pciutils
git clone --branch v0.1.3 --depth 1 https://github.com/XylolabsInc/dx-open-driver.git
cd dx-open-driver
sudo ./install.sh
./install.sh --status
```

`install.sh` downloads DEEPX's v2.7.0 driver, applies our patches, and builds and loads the two modules. The output of `--status` should contain these lines, with your kernel version in the first, followed by the device nodes, including `/dev/dxrt0`:

```text
dxm1-open/3.2.3, 7.0.0-48-generic, x86_64: installed
module: dx_dma loaded
module: dxrt_driver loaded
```

With v0.1.3, `--status` also prints `devices: none (/dev/dxrt* absent)` after a good install. If `/dev/dxrt0` is listed above that line, ignore it.

DKMS rebuilds the modules after each kernel update if the headers for the new kernel are installed. On Debian, `sudo apt install linux-headers-amd64` keeps them up to date. DEEPX's own `dxrt-driver-dkms` is taken out of DKMS, because it would replace them at the next boot.

The sources of other `dxm1-open` versions and of DEEPX's package are kept. To see them before you install, run `./install.sh --dry-run`. `sudo ./install.sh --remove-old` deletes them.

At boot, Linux loads `dx_dma` for the card but not `dxrt_driver`. If `/dev/dxrt*`
is missing after a reboot, run `sudo modprobe dxrt_driver`. This line, which
DEEPX's own package also installs, makes it load every time:

```sh
echo 'softdep dx_dma post: dxrt_driver' | sudo tee /etc/modprobe.d/dx_dma.conf
```

To use the card without root, add the [udev rule](#device-permissions). Then install [dx-open-runtime](https://github.com/XylolabsInc/dx-open-runtime) and read the firmware version with `dx_open_rt --info`.

For a Thunderbolt or USB4 enclosure, see [thunderbolt-linux/README.md](thunderbolt-linux/README.md). [driver/README.md](driver/README.md) lists the patches and build variables.

## Quickstart for agents

Start Claude Code, Codex or another coding agent in an empty folder and paste this:

```text
Set up https://github.com/XylolabsInc/dx-open-driver for me.
Read README.md, AGENTS.md and docs/agent-quickstart.md there first, then follow
docs/agent-quickstart.md. Show me the real output of the smoke test. It should end with:
PACKAGE_VERSION="3.2.3"
Ask me before you use sudo, install a driver or open a card.
```

[docs/agent-quickstart.md](docs/agent-quickstart.md) has the host checks, install steps with fixed versions and fixes for common errors.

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
