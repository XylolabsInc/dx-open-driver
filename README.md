<!-- SPDX-License-Identifier: GPL-2.0-only
     Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. -->

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="https://raw.githubusercontent.com/XylolabsInc/xylo-npu-runtime/main/assets/xylolabs-lockup-dark.svg">
    <img src="https://raw.githubusercontent.com/XylolabsInc/xylo-npu-runtime/main/assets/xylolabs-lockup.svg" alt="Xylolabs" width="320">
  </picture>
</p>

<h1 align="center">dx-open-driver: Linux driver for the DEEPX DX-M1 NPU</h1>

<p align="center">
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-GPL--2.0--only-555555" alt="GPL-2.0-only license"></a>
  <img src="https://img.shields.io/badge/language-C-007ec6" alt="Language C">
  <a href="https://huggingface.co/collections/Xylolabs/deepx-npu-6b1e5fb272765c22db796cf5"><img src="https://img.shields.io/badge/Hugging%20Face-collection-ffbf00" alt="Hugging Face collection"></a>
  <a href="docs/README.md"><img src="https://img.shields.io/badge/docs-read-007ec6" alt="Documentation"></a>
</p>

Linux kernel driver for the DEEPX DX-M1, packaged for DKMS as `dxm1-open` 3.3.3.
The full source of the `dx_dma` and `dxrt_driver` modules is in
[driver/modules](driver/modules). It is based on DEEPX's GPL-2.0
[dx_rt_npu_linux_driver v2.7.1](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/tree/v2.7.1),
with [our changes](docs/changes-from-upstream.md) on top. DEEPX's message
ioctl is unchanged, so `libdxrt.so` should keep working,
and [xylo-npu-runtime](https://github.com/XylolabsInc/xylo-npu-runtime)
uses the extra execution ioctls.

## Quickstart with agents

Give your coding agent this prompt:

```text
Set up https://github.com/XylolabsInc/dx-open-driver by following its docs/agent-quickstart.md
```

## Slowstart for humans

You need a DX-M1, Linux 6.12 or newer (check with `uname -r`) and root. Stop every program that uses the card first.

If Secure Boot is on (`mokutil --sb-state`), [enroll the DKMS key](#secure-boot) before you run `install.sh`. Otherwise the installer unloads the old driver and the new one can't load.

On Ubuntu or Debian:

```sh
sudo apt install -y dkms git build-essential "linux-headers-$(uname -r)" kmod psmisc pciutils
git clone --branch v0.2.3 --depth 1 https://github.com/XylolabsInc/dx-open-driver.git
cd dx-open-driver
sudo ./install.sh   # with Secure Boot on, enroll the DKMS key first
./install.sh --status
```

`install.sh` builds the two modules from the source in this repository while the old driver still runs, then switches over and loads them. It downloads nothing. The output of `--status` should contain these lines, with your kernel version in the first, followed by the device nodes, including `/dev/dxrt0`:

```text
dxm1-open/3.3.3, 7.0.0-48-generic, x86_64: installed
module: dx_dma loaded
module: dxrt_driver loaded
```

DKMS rebuilds the modules after each kernel update if the headers for the new kernel are installed. On Debian, `sudo apt install linux-headers-amd64` keeps them up to date (on Debian 12 with `-t bookworm-backports`, like its 6.12 kernel). DEEPX's own `dxrt-driver-dkms` is taken out of DKMS, because it would replace them at the next boot.

The sources of other `dxm1-open` versions and of DEEPX's package are kept. To see them before you install, run `./install.sh --dry-run`. `sudo ./install.sh --remove-old` deletes them.

At boot, Linux loads `dx_dma` for the card but not `dxrt_driver`. The installer adds the missing line, `softdep dx_dma post: dxrt_driver`, in `/etc/modprobe.d/dx_dma.conf`, as DEEPX's own package does. If that file already has other content, it is left alone and the installer prints the line for you to add.

To use the card without root, add the [udev rule](#device-permissions). Then install [xylo-npu-runtime](https://github.com/XylolabsInc/xylo-npu-runtime) and read the firmware version with `dx_open_rt --info`.

For a Thunderbolt or USB4 enclosure, see [thunderbolt-linux/README.md](thunderbolt-linux/README.md). [driver/README.md](driver/README.md) describes the source folders and build scripts, and [docs/agent-quickstart.md](docs/agent-quickstart.md) lists common failures.

## Secure Boot

With Secure Boot on, the kernel loads the modules only if the key that DKMS signs them with is enrolled. If you have not enrolled it yet, do so in the clone, after `cd dx-open-driver` and before `sudo ./install.sh`. In a clone of dx-open-suite, work in its `driver/` folder. On Debian, run `sudo apt install openssl mokutil` first if either is missing.

1. If the certificate in the table already exists, go to step 2. Otherwise create the key. The command for Debian 12 builds the modules, which creates the key, and installs nothing.

   | System | Command | Certificate |
   | --- | --- | --- |
   | Ubuntu, Linux Mint | `sudo update-secureboot-policy --new-key` | `/var/lib/shim-signed/mok/MOK.der` |
   | Debian 13 or newer | `sudo dkms generate_mok` | `/var/lib/dkms/mok.pub` |
   | Debian 12 | `sudo bash driver/prepare.sh /usr/src/dxm1-open-3.3.3 && sudo dkms build dxm1-open/3.3.3` | `/var/lib/dkms/mok.pub` |

2. Run `sudo mokutil --import CERTIFICATE` with the path from the table. It asks for a one-time password.
3. Reboot, choose `Enroll MOK` in the blue screen and enter the password. The DKMS README has [pictures](https://github.com/dkms-project/dkms#secure-boot).

If you ran the installer before enrolling the key, run it again afterwards.

## Device permissions

The device nodes are created with mode `0660` and owner `root`, so other users
need a udev rule. Give only users you trust access to `/dev/dxrt*`: a program
that can open the device can harm the whole PC. `ls -l /dev/dxrt*` should show
`crw-rw----`; if it shows `crw-rw-rw-`, remove the udev rule that opens it to
everyone and use this one, which gives the `dxnpu` group access:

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

This deletes every `dxm1-open` version, after listing them. It also
deletes `/etc/modprobe.d/dx_dma.conf` if that file holds only the boot line and
DEEPX's package is not installed.

To go back to an older version that `dkms status` still lists, as root:

```sh
old=3.2.3  # the version to go back to
rmmod dxrt_driver dx_dma
dkms uninstall dxm1-open/3.3.3 -k "$(uname -r)"
dkms install "dxm1-open/$old" -k "$(uname -r)"
dkms remove dxm1-open/3.3.3 --all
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
| 3.3.0 to 3.3.3 | 3 + ABI 4 (`FAST_CAPS_V2`, `EXEC_SUBMIT`/`EXEC_WAIT`, `EXEC_CHAIN`) | Synchronous `Session` by default; opt-in `--async-reap`, `Session::run_chain`, and `dx_uapi` probes |

## Documentation

[docs/README.md](docs/README.md) covers the ioctls and module parameters,
DMA buffers, recovery, test results and licensing. The
[dx-open-suite](https://github.com/XylolabsInc/dx-open-suite) repository
builds the driver together with the runtime and compiler.

## License

`driver/` is [GPL-2.0-only](LICENSE) and derived from DEEPX's driver, Copyright (C) 2018- DEEPX Ltd.
It includes code from the Linux kernel and the Xilinx XDMA driver; [NOTICE](NOTICE) names the
copyright holders. `thunderbolt-linux/` is Apache-2.0. Our changes are
Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc.

## Trademarks

Independent community project; not affiliated with, endorsed by, or sponsored by DEEPX Co., Ltd. DEEPX and DX-M1 are trademarks or registered trademarks of DEEPX Co., Ltd.
