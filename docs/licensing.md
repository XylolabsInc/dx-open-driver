<!-- SPDX-License-Identifier: GPL-2.0-only -->

# Driver licensing

The series applies to public DEEPX driver v2.7.0 at `8455be6`, as recorded in [NOTICE](../NOTICE). That tag's root license has a DEEPX proprietary notice. The kernel files patched here carry per-file `GPL-2.0` tags and the modules declare `GPL v2`. The patch files are licensed `GPL-2.0-only` and preserve the upstream copyright notices. [Upstream v2.7.0 license](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/blob/v2.7.0/LICENSE)

DEEPX relicensed the upstream driver at v2.7.1. Its root license identifies `GPL-2.0-only` and its `modules/include/dxrt_drv.h` and `modules/include/dx_message.h` use `GPL-2.0-only WITH Linux-syscall-note`. The exception in those headers applies to their userspace interface use. The table records each tag as shipped. The current series still builds on the v2.7.0 files, and its added `dx_fast.h` carries its own `GPL-2.0-only` tag. [DEEPX v2.7.1 release notes](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/blob/v2.7.1/RELEASE_NOTES.md), [license](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/blob/v2.7.1/LICENSE), [ioctl header](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/blob/v2.7.1/modules/include/dxrt_drv.h), and [message header](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/blob/v2.7.1/modules/include/dx_message.h)

## Module source tags

Paths below are relative to the staged `modules/` tree. For upstream files, the entries come from the SPDX line at each public tag. The four added files take their tags from the patch that creates them. [v2.7.0 sources](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/tree/v2.7.0/modules), [v2.7.1 sources](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/tree/v2.7.1/modules), [ABI patch](../driver/patches/0002-dxm1-exec.patch), and [trace patch](../driver/patches/0003-dxm1-dispatch-latency.patch)

| File | Patched v2.7.0 | Public v2.7.1 |
| --- | --- | --- |
| `include/dx_fast.h` | `GPL-2.0-only` | Absent |
| `include/dx_fast_trace.h` | `GPL-2.0-only` | Absent |
| `include/dx_message.h` (companion ioctl header) | `GPL-2.0` | `GPL-2.0-only WITH Linux-syscall-note` |
| `include/dx_pcie_api.h` | `GPL-2.0` | `GPL-2.0` |
| `include/dxrt_drv.h` | `GPL-2.0` | `GPL-2.0-only WITH Linux-syscall-note` |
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
| `pci_deepx/include/dw-edma-core.h` | `GPL-2.0` | `GPL-2.0` |
| `pci_deepx/include/dw-edma-thread.h` | `GPL-2.0` | `GPL-2.0` |
| `pci_deepx/include/dw-edma-v0-core.h` | `GPL-2.0` | `GPL-2.0` |
| `pci_deepx/include/dx_buf_registry.h` | `GPL-2.0` | `GPL-2.0` |
| `pci_deepx/include/dx_cdev.h` | `GPL-2.0` | `GPL-2.0` |
| `pci_deepx/include/dx_link_health.h` | `GPL-2.0` | `GPL-2.0` |
| `pci_deepx/include/dx_util.h` | `GPL-2.0` | `GPL-2.0` |
| `rt/dxrt_drv_cdev.c` | `GPL-2.0` | `GPL-2.0` |
| `rt/dxrt_drv_message.c` | `GPL-2.0` | `GPL-2.0` |
| `rt/dxrt_drv_queue.c` | `GPL-2.0` | `GPL-2.0` |
| `rt/dxrt_drv_recovery.c` | `GPL-2.0` | `GPL-2.0` |
| `rt/dxrt_fast.inc` | `GPL-2.0-only` | Absent |

## Files in this repository

The root `README.md`, documentation in `docs/`, and `driver/README.md`, `driver/build.sh`, `driver/prepare.sh`, `driver/install.sh`, `driver/dkms.conf` and each `driver/patches/*.patch` carry `GPL-2.0-only`. `driver/patches/.gitattributes` has no SPDX line. The root [LICENSE](../LICENSE) is the GPL version 2 text, and [NOTICE](../NOTICE) records the source and terms. `thunderbolt-linux/README.md`, `setup-thunderbolt-linux.sh`, `verify-thunderbolt-hotplug.sh` and `99-dxm1-thunderbolt.rules` carry `Apache-2.0`, with the text in [thunderbolt-linux/LICENSE](../thunderbolt-linux/LICENSE). The separate Rust runtime is Apache-2.0, as recorded in its [license](https://github.com/XylolabsInc/dx-open-runtime/blob/main/LICENSE).
