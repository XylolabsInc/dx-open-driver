<!-- SPDX-License-Identifier: GPL-2.0-only
     Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. -->

# `dxm1-open` 3.2.3 patches and build

To install the driver, follow the [repository README](../README.md#quickstart-for-agents).
This page describes what the scripts here do.

## Patch series

The patches apply in order on [DEEPX-AI/dx_rt_npu_linux_driver v2.7.0](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/tree/v2.7.0).
`DXRT_IOCTL_MESSAGE` (`0x40184400`) is unchanged, so `libdxrt.so` still works.
Rationale and measurements: [docs/changes-from-upstream.md](../docs/changes-from-upstream.md).

- `0001`: [Thunderbolt/USB4 PCIe lifetime and link recovery](patches/0001-dxm1-thunderbolt-usb4-resilience.patch)
- `0002`: [Shared DMA mappings, `EXEC_SYNC`, 3-core `EXEC_BATCH`](patches/0002-dxm1-exec.patch)
- `0003`: [Polled DMA, fewer message-RAM reads, response-slot polling](patches/0003-dxm1-dispatch-latency.patch)
- `0004`: [4 MiB window, polled SG, async execution, and chains](patches/0004-dxm1-v32-window-async-pdma.patch)
- `0005` / `0006`: [ABI 3 1 MiB mapping cap](patches/0005-dxm1-v32-abi3-cap-sg-blocks.patch) and [opt-in polled SG](patches/0006-dxm1-v32-sg-opt-in.patch)
- `0007` to `0009`: [no device fence on late/mismatched replies](patches/0007-dxm1-v32-no-lockout.patch), [abandoned DMA reclaim](patches/0008-dxm1-v32-free-held-dma.patch), and [reclaim hardening](patches/0009-dxm1-v32-reclaim-hardening.patch)
- `0010`: [Linux 7.3 build support and the V3 high-queue address](patches/0010-dxm1-kernel-7.3-and-high-queue.patch)

## Scripts

| Script | What it does |
| --- | --- |
| `prepare.sh OUT` | Copies the upstream `modules/` tree into an empty `OUT` and applies every patch with `git apply --whitespace=error-all` |
| `build.sh OUT [KERNEL_RELEASE]` | Runs `prepare.sh`, builds against `/lib/modules/KERNEL_RELEASE/build` (default: running kernel) and copies `dx_dma.ko` and `dxrt_driver.ko` into `OUT` |
| `install.sh` | Run as root through the top-level `install.sh`. Lists other `dxm1-open` and `dxrt-driver-dkms` versions and keeps their sources (`--remove-old` deletes them, `--dry-run` only prints the plan). Puts the patched tree in `/usr/src/dxm1-open-3.2.3`, runs `dkms add` and `build` while the old driver still runs, then unloads it, runs `dkms install` and loads `dxrt_driver` |

`prepare.sh` finds the upstream source in this order:

1. `DX_SOURCE`, if set.
2. `/usr/src/dxrt-driver-dkms-2.7.0-2`, left by DEEPX's own DKMS package.
3. A shallow clone of `DX_UPSTREAM_URL` at `DX_UPSTREAM_TAG` (defaults: the DEEPX repository and `v2.7.0`). Set `DX_AUTO_FETCH=0` to turn this off.

`build.sh` runs `make` with `-j4`; set `JOBS` to change that. The DKMS entry
([dkms.conf](dkms.conf)) sets `AUTOINSTALL="yes"`, so DKMS rebuilds the
modules when a new kernel is installed.

## Reference

- ioctls, sysfs and module parameters (`fast_opt`, `fast_sg_max_blocks`, `fast_trace`): [docs/interfaces.md](../docs/interfaces.md)
- DMA windows, pinned buffers and polled SG: [docs/dma-and-memory.md](../docs/dma-and-memory.md)
- Session errors, `--recover`, held-memory reclaim and PCIe removal: [docs/recovery-and-reset.md](../docs/recovery-and-reset.md)
- Dispatch latency and probe commands: [docs/testing.md](../docs/testing.md)

License: [LICENSE](../LICENSE) (GPL-2.0-only), [NOTICE](../NOTICE).
