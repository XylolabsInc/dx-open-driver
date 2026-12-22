<!-- SPDX-License-Identifier: GPL-2.0-only
     Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. -->

# Driver licensing

This patchset targets public DEEPX driver v2.7.1 at `815a038`. DEEPX licensed the driver repository under GPL-2.0-only and applied the Linux syscall note to `modules/include/dxrt_drv.h` and `modules/include/dx_message.h`. Patch files are GPL-2.0-only and preserve the upstream notices, including the restored Synopsys and Xilinx attributions. [NOTICE](../NOTICE), [upstream LICENSE](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/blob/v2.7.1/LICENSE), [upstream release notes](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/blob/v2.7.1/RELEASE_NOTES.md).

## Module source tags

Paths are relative to staged `modules/` ([v2.7.1](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/tree/v2.7.1/modules), [patch 0002](../driver/patches/0002-dxm1-exec.patch), [patch 0003](../driver/patches/0003-dxm1-dispatch-latency.patch)):

| File | Patched v2.7.1 | Public v2.7.1 |
| --- | --- | --- |
| `include/dx_fast.h` | `GPL-2.0-only` | Absent |
| `include/dx_fast_trace.h` | `GPL-2.0-only` | Absent |
| `include/dx_message.h` (companion ioctl header) | `GPL-2.0-only WITH Linux-syscall-note` | `GPL-2.0-only WITH Linux-syscall-note` |
| `include/dx_pcie_api.h` | `GPL-2.0` | `GPL-2.0` |
| `include/dxrt_drv.h` | `GPL-2.0-only WITH Linux-syscall-note` | `GPL-2.0-only WITH Linux-syscall-note` |
| `pci_deepx/dw-edma-core.c` | `GPL-2.0` | `GPL-2.0` |
| `pci_deepx/dw-edma-pcie.c` | `GPL-2.0` | `GPL-2.0` |
| `pci_deepx/dw-edma-thread.c` | `GPL-2.0` | `GPL-2.0` |
| `pci_deepx/dw-edma-v0-core.c` | `GPL-2.0` | `GPL-2.0` |
| `pci_deepx/dw-edma-v0-debugfs.c` | `GPL-2.0` | `GPL-2.0` |
| `pci_deepx/dx_buf_registry.c` | `GPL-2.0` | `GPL-2.0` |
| `pci_deepx/dx_cdev.c` | `GPL-2.0` | `GPL-2.0` |
| `pci_deepx/dx_cdev_ctrl.c` | `GPL-2.0` | `GPL-2.0` |
| `pci_deepx/dx_dma_sysfs.c` | `GPL-2.0` | `GPL-2.0` |
| `pci_deepx/dx_fast_dma.inc` | `GPL-2.0-only` | Absent |
| `pci_deepx/dx_link_health.c` | `GPL-2.0` | `GPL-2.0` |
| `pci_deepx/dx_message.c` | `GPL-2.0` | `GPL-2.0` |
| `pci_deepx/dx_sgdma.c` | `GPL-2.0` | `GPL-2.0` |
| `pci_deepx/dx_sgdma_cdev.c` | `GPL-2.0` | `GPL-2.0` |
| `pci_deepx/dx_util.c` | `GPL-2.0` | `GPL-2.0` |
| `pci_deepx/include/dmaengine.h` | `GPL-2.0` | `GPL-2.0` |
| `pci_deepx/include/dw-edma-core.h` | `GPL-2.0` | `GPL-2.0` |
| `pci_deepx/include/dw-edma-thread.h` | `GPL-2.0` | `GPL-2.0` |
| `pci_deepx/include/dw-edma-v0-core.h` | `GPL-2.0` | `GPL-2.0` |
| `pci_deepx/include/dx_buf_registry.h` | `GPL-2.0` | `GPL-2.0` |
| `pci_deepx/include/dx_cdev.h` | `GPL-2.0` | `GPL-2.0` |
| `pci_deepx/include/dx_link_health.h` | `GPL-2.0` | `GPL-2.0` |
| `pci_deepx/include/dx_util.h` | `GPL-2.0` | `GPL-2.0` |
| `rt/dxrt_drv_cdev.c` | `GPL-2.0` | `GPL-2.0` |
| `rt/dxrt_drv_dl.c` | `GPL-2.0` | `GPL-2.0` |
| `rt/dxrt_drv_message.c` | `GPL-2.0` | `GPL-2.0` |
| `rt/dxrt_drv_queue.c` | `GPL-2.0` | `GPL-2.0` |
| `rt/dxrt_drv_recovery.c` | `GPL-2.0` | `GPL-2.0` |
| `rt/dxrt_fast.inc` | `GPL-2.0-only` | Absent |

## Files in this repository

- `GPL-2.0-only` (GPL version 2 in [LICENSE](../LICENSE), [NOTICE](../NOTICE)): `README.md`, `docs/*`, `driver/{README.md,build.sh,prepare.sh,install.sh,dkms.conf}`, `driver/patches/*.patch` (`driver/patches/.gitattributes` has no SPDX line).
- `Apache-2.0` ([thunderbolt-linux/LICENSE](../thunderbolt-linux/LICENSE)): `thunderbolt-linux/{README.md,setup-thunderbolt-linux.sh,verify-thunderbolt-hotplug.sh,99-dxm1-thunderbolt.rules}`.
- Separate Rust runtime: `Apache-2.0` ([dx-open-runtime LICENSE](https://github.com/XylolabsInc/dx-open-runtime/blob/main/LICENSE)).
