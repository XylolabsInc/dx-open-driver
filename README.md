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
  <a href="https://github.com/XylolabsInc/xylo-npu-runtime/blob/main/docs/README.md"><img src="https://img.shields.io/badge/docs-read-007ec6" alt="Documentation"></a>
</p>

Linux kernel driver for the DEEPX DX-M1, packaged for DKMS as `dxm1-open` 3.3.3.
The full source of the `dx_dma` and `dxrt_driver` modules is in
[driver/modules](driver/modules). It is based on DEEPX's GPL-2.0
[dx_rt_npu_linux_driver v2.7.1](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/tree/v2.7.1).
DEEPX's message ioctl is unchanged, so `libdxrt.so` should keep working, and
`xylo-npu-runtime` uses the extra execution ioctls.

## Quickstart with agents

Give your coding agent this prompt:

```text
Set up https://github.com/XylolabsInc/dx-open-driver by following its docs/agent-quickstart.md
```

## Install

You need a DX-M1, Linux 6.12 or newer (check with `uname -r`) and root. Stop every program that uses the card first.

If Secure Boot is on (`mokutil --sb-state`), enroll the DKMS key before you run `install.sh`. Otherwise the installer unloads the old driver and the new one can't load.

On Ubuntu or Debian:

```sh
sudo apt install -y dkms git build-essential "linux-headers-$(uname -r)" kmod psmisc pciutils
git clone --branch v0.2.3 --depth 1 https://github.com/XylolabsInc/dx-open-driver.git
cd dx-open-driver
sudo ./install.sh   # with Secure Boot on, enroll the DKMS key first
./install.sh --status
```

Uninstall:

```sh
sudo ./install.sh --uninstall
```

Give only users you trust access to `/dev/dxrt*`: a program that can open the device can harm the whole PC.

When a firmware reply times out, the driver fences the card and every client gets `EIO`. Stop all clients and run `sudo "$(command -v dx_open_rt)" --recover`. Don't reload `dxrt_driver` instead: that skips the DMA reset and firmware reboot.

## Documentation

Driver interfaces, DMA buffers, Secure Boot key enrollment, udev permissions, DKMS rollback, Thunderbolt/USB4 setup, recovery, upstream changes, and testing are in the [unified runtime documentation](https://github.com/XylolabsInc/xylo-npu-runtime/blob/main/docs/README.md).

## License

`driver/` is [GPL-2.0-only](LICENSE) and derived from DEEPX's driver, Copyright (C) 2018- DEEPX Ltd.
It includes code from the Linux kernel and the Xilinx XDMA driver; [NOTICE](NOTICE) names the
copyright holders. `thunderbolt-linux/` is Apache-2.0. Our changes are
Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc.

## Trademarks

Independent community project; not affiliated with, endorsed by, or sponsored by DEEPX Co., Ltd. DEEPX and DX-M1 are trademarks or registered trademarks of DEEPX Co., Ltd.
