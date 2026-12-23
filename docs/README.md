<!-- SPDX-License-Identifier: GPL-2.0-only
     Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. -->

# Driver engineering documentation

`dxm1-open` is a DKMS patch series for the DX-M1 PCIe driver. Install it with the [README](../README.md#quickstart-for-humans). The patch list and build scripts are in [driver/README.md](../driver/README.md). The userspace side is [dx-open-runtime](https://github.com/XylolabsInc/dx-open-runtime/blob/main/docs/README.md), and [dx-open-suite](https://github.com/XylolabsInc/dx-open-suite) builds the whole stack.

| Topic | Where to look |
| --- | --- |
| Patch order, rationale, and measured effects | [Changes from upstream](changes-from-upstream.md) |
| ioctl contracts, sysfs, and module parameters | [Interfaces](interfaces.md) |
| Coherent windows, pinned pages, and DMA ownership | [DMA and memory](dma-and-memory.md) |
| Session errors, firmware recovery, and PCIe removal | [Recovery and reset](recovery-and-reset.md) |
| Build checks, hardware receipts, and regression probes | [Testing](testing.md) |
| Patch base, upstream relicensing, and SPDX inventory | [Licensing](licensing.md) |
