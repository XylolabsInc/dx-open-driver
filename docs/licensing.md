<!-- SPDX-License-Identifier: GPL-2.0-only
     Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. -->

# Driver licensing

`driver/modules` is derived from DEEPX driver v2.7.1, which DEEPX licenses `GPL-2.0-only` ([driver/LICENSE](../driver/LICENSE), [driver/COPYING](../driver/COPYING), [v2.7.1 release notes](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/blob/v2.7.1/RELEASE_NOTES.md)). Every file keeps its SPDX tag and copyright lines. `modules/include/dxrt_drv.h` and `modules/include/dx_message.h` carry `GPL-2.0-only WITH Linux-syscall-note`. The copyright holders of the code that DEEPX took from the Linux kernel and from Xilinx are in [NOTICE](../NOTICE).

## Files we added or changed

Paths are relative to `driver/modules/`. Files not listed are unchanged from [v2.7.1](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/tree/v2.7.1/modules).

| File | License | Added or changed |
| --- | --- | --- |
| `device.mk` | `GPL-2.0` | changed |
| `include/dx_fast.h` | `GPL-2.0-only` | added |
| `include/dx_fast_trace.h` | `GPL-2.0-only` | added |
| `include/dx_pcie_api.h` | `GPL-2.0` | changed |
| `include/dxrt_drv.h` | `GPL-2.0-only WITH Linux-syscall-note` | changed |
| `pci_deepx/Kbuild` | `GPL-2.0` | changed |
| `pci_deepx/dw-edma-core.c` | `GPL-2.0` | changed |
| `pci_deepx/dw-edma-pcie.c` | `GPL-2.0` | changed |
| `pci_deepx/dw-edma-thread.c` | `GPL-2.0` | changed |
| `pci_deepx/dw-edma-v0-core.c` | `GPL-2.0` | changed |
| `pci_deepx/dw-edma-v0-debugfs.c` | `GPL-2.0` | changed |
| `pci_deepx/dx_buf_registry.c` | `GPL-2.0` | changed |
| `pci_deepx/dx_cdev.c` | `GPL-2.0` | changed |
| `pci_deepx/dx_cdev_ctrl.c` | `GPL-2.0` | changed |
| `pci_deepx/dx_dma_sysfs.c` | `GPL-2.0` | changed |
| `pci_deepx/dx_fast_dma.inc` | `GPL-2.0-only` | added |
| `pci_deepx/dx_link_health.c` | `GPL-2.0` | changed |
| `pci_deepx/dx_message.c` | `GPL-2.0` | changed |
| `pci_deepx/dx_sgdma.c` | `GPL-2.0` | changed |
| `pci_deepx/dx_sgdma_cdev.c` | `GPL-2.0` | changed |
| `pci_deepx/dx_util.c` | `GPL-2.0` | changed |
| `pci_deepx/include/dmaengine.h` | `GPL-2.0` | changed |
| `pci_deepx/include/dw-edma-core.h` | `GPL-2.0` | changed |
| `pci_deepx/include/dw-edma-thread.h` | `GPL-2.0` | changed |
| `pci_deepx/include/dw-edma-v0-core.h` | `GPL-2.0` | changed |
| `pci_deepx/include/dx_buf_registry.h` | `GPL-2.0` | changed |
| `pci_deepx/include/dx_cdev.h` | `GPL-2.0` | changed |
| `pci_deepx/include/dx_link_health.h` | `GPL-2.0` | changed |
| `pci_deepx/include/dx_util.h` | `GPL-2.0` | changed |
| `pci_deepx/release.ver` | version number only | changed |
| `rt/Kbuild` | `GPL-2.0` | changed |
| `rt/dxrt_drv_cdev.c` | `GPL-2.0` | changed |
| `rt/dxrt_drv_message.c` | `GPL-2.0` | changed |
| `rt/dxrt_drv_queue.c` | `GPL-2.0` | changed |
| `rt/dxrt_drv_recovery.c` | `GPL-2.0` | changed |
| `rt/dxrt_fast.inc` | `GPL-2.0-only` | added |

## Other files

- `GPL-2.0-only` ([LICENSE](../LICENSE)): `README.md`, `AGENTS.md`, `Makefile`, `install.sh`, `docs/`, `tests/` and the scripts, `dkms.conf` and README in `driver/`.
- `Apache-2.0` ([thunderbolt-linux/LICENSE](../thunderbolt-linux/LICENSE)): `thunderbolt-linux/`.
- `Apache-2.0`: the Rust runtime, in [xylo-npu-runtime](https://github.com/XylolabsInc/xylo-npu-runtime/blob/main/LICENSE).
