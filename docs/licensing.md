<!-- SPDX-License-Identifier: GPL-2.0-only
     Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. -->

# Driver licensing

The patches and scripts in `driver/` are `GPL-2.0-only` ([LICENSE](../LICENSE), [NOTICE](../NOTICE)). They patch DEEPX's driver v2.7.0 (`8455be6`). Every patched kernel file carries a `GPL-2.0` tag and the modules declare `MODULE_LICENSE("GPL v2")`, while the root [LICENSE](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/blob/v2.7.0/LICENSE) of v2.7.0 is a proprietary notice. With v2.7.1, DEEPX changed that file to `GPL-2.0-only` ([release notes](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/blob/v2.7.1/RELEASE_NOTES.md)). Upstream copyright lines stay as they are.

| Files | License |
| --- | --- |
| Files that our patches add: `include/dx_fast.h`, `include/dx_fast_trace.h`, `pci_deepx/dx_fast_dma.inc`, `rt/dxrt_fast.inc` | `GPL-2.0-only` |
| All other files that our patches change | `GPL-2.0`, as upstream |
| `README.md`, `AGENTS.md`, `Makefile`, `install.sh`, `docs/`, `tests/` | `GPL-2.0-only` |
| `thunderbolt-linux/` | `Apache-2.0` ([LICENSE](../thunderbolt-linux/LICENSE)) |

The runtime, [dx-open-runtime](https://github.com/XylolabsInc/dx-open-runtime/blob/main/LICENSE), is `Apache-2.0`.
