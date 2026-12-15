<!-- SPDX-License-Identifier: GPL-2.0-only -->

# Driver engineering documentation

`dxm1-open` is a DKMS patch series for the DX-M1 PCIe driver. Follow the [build and install instructions](../driver/README.md) to stage the modules, and use the [runtime device guide](https://github.com/XylolabsInc/dx-open-runtime) for the userspace API.

| Topic | Where to look |
| --- | --- |
| Patch order, rationale, and measured effects | [Changes from upstream](changes-from-upstream.md) |
| ioctl contracts, sysfs, and module parameters | [Interfaces](interfaces.md) |
| Coherent windows, pinned pages, and DMA ownership | [DMA and memory](dma-and-memory.md) |
| Session errors, firmware recovery, and PCIe removal | [Recovery and reset](recovery-and-reset.md) |
| Build checks, hardware receipts, and regression probes | [Testing](testing.md) |
| Patch base, upstream relicensing, and SPDX inventory | [Licensing](licensing.md) |
