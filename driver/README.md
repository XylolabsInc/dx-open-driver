<!-- SPDX-License-Identifier: GPL-2.0-only
     Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. -->

# DX-M1 Linux driver (`dxm1-open 3.2.2`)

DKMS patchset for `dx_dma` and `dxrt_driver` on [DEEPX-AI/dx_rt_npu_linux_driver v2.7.0](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/tree/v2.7.0). Keeps `DXRT_IOCTL_MESSAGE` (`0x40184400`) compatible with `libdxrt.so` while adding Execution ABI 3 and 4 ioctls for [dx-open-runtime](https://github.com/XylolabsInc/dx-open-runtime).

## Patch series

Full rationale and verification notes live in [docs/changes-from-upstream.md](../docs/changes-from-upstream.md):

- `0001`: [Thunderbolt/USB4 PCIe lifetime and link recovery](patches/0001-dxm1-thunderbolt-usb4-resilience.patch)
- `0002`: [Shared DMA mappings, `EXEC_SYNC`, 3-core `EXEC_BATCH`](patches/0002-dxm1-exec.patch)
- `0003`: [Polled DMA, fewer message-RAM reads, response-slot polling](patches/0003-dxm1-dispatch-latency.patch)
- `0004`: [4 MiB window, polled SG, async execution, and chains](patches/0004-dxm1-v32-window-async-pdma.patch)
- `0005` / `0006`: [ABI 3 1 MiB mapping cap](patches/0005-dxm1-v32-abi3-cap-sg-blocks.patch) and [opt-in polled SG](patches/0006-dxm1-v32-sg-opt-in.patch)
- `0007` to `0009`: [no device fence on late/mismatched replies](patches/0007-dxm1-v32-no-lockout.patch), [abandoned DMA reclaim](patches/0008-dxm1-v32-free-held-dma.patch), and [reclaim hardening](patches/0009-dxm1-v32-reclaim-hardening.patch)

## Install (DKMS)

Requires kernel headers, `dkms`, `git`, `make`, and an upstream v2.7.0 tree (`DX_SOURCE`, defaults to `/usr/src/dxrt-driver-dkms-2.7.0-2` on upgrade). Stop DX-M1 clients first.

```sh
sudo env DX_SOURCE=/path/to/dx_rt_npu_linux_driver bash driver/install.sh
```

Stages `/usr/src/dxm1-open-3.2.2`, replaces prior `dxrt-driver-dkms` or `dxm1-open` entries, installs (`AUTOINSTALL="yes"`), and loads `dxrt_driver`. Device nodes use mode `0660`; grant access via udev (e.g., `SUBSYSTEM=="dxrt", GROUP="dxnpu", MODE="0660"`).

Check version and capabilities with `dx_open_rt`:

```sh
dkms status -m dxm1-open
dx_open_rt --info
dx_open_rt --caps
```

Uninstall (stop clients first):

```sh
sudo rmmod dxrt_driver dx_dma
sudo dkms remove -m dxm1-open -v 3.2.2 --all
sudo rm -rf /usr/src/dxm1-open-3.2.2 && sudo depmod -a
```

## Build without installing

```sh
out=$(mktemp -d /tmp/dxm1-build.XXXXXXXX)
DX_SOURCE=/path/to/dx_rt_npu_linux_driver bash driver/build.sh "$out"
```

## Reference documentation

- ioctls (ABI 3/4), sysfs, and module parameters (`fast_opt`, `fast_sg_max_blocks`, `fast_trace`): [docs/interfaces.md](../docs/interfaces.md)
- Coherent windows, pinned buffers, and polled SG fallback: [docs/dma-and-memory.md](../docs/dma-and-memory.md)
- Session errors, `--recover`, held-memory reclaim, and PCIe removal: [docs/recovery-and-reset.md](../docs/recovery-and-reset.md)
- Dispatch latency measurements and probe commands: [docs/testing.md](../docs/testing.md)

License: [LICENSE](../LICENSE) (GPL-2.0-only), [NOTICE](../NOTICE).
