<!-- SPDX-License-Identifier: Apache-2.0
     Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. -->

# DX-M1 over Thunderbolt 3/4 and USB4

Setup helper for DX-M1 (`1ff4:0100`) in PCIe-tunneled Thunderbolt/USB4 M.2 enclosures. Installs [`dxm1-open 3.2.2`](../driver/README.md) ([0001-dxm1-thunderbolt-usb4-resilience.patch](../driver/patches/0001-dxm1-thunderbolt-usb4-resilience.patch)), udev permissions (`dxnpu`, mode `0660`), and `boltctl` authorization.

## Install

Recommended kernel boot options (IOMMU enabled):

```text
pcie_aspm.policy=performance pcie_port_pm=off pci=realloc,hpmmiosize=64M,hpmmioprefsize=512M,hpbussize=0x20
```

Find enclosure UUID via `boltctl list`, stop DX-M1 clients, and run from the repository root (upstream `v2.7.0` is fetched automatically unless `DX_SOURCE` is set):

```sh
sudo ./install.sh --thunderbolt --enroll UUID     # trust permanently
sudo ./install.sh --thunderbolt --authorize UUID  # one-time authorize
sudo ./install.sh --thunderbolt                   # tunnel already authorized (--no-bolt)
```

You can also invoke `./setup-thunderbolt-linux.sh` directly inside this directory with `--enroll UUID`, `--authorize UUID`, or `--no-bolt`. Add trusted users to `dxnpu` and re-login. Physical enclosure hotplug remains open on hardware.

## Verify

```sh
./verify-thunderbolt-hotplug.sh
./verify-thunderbolt-hotplug.sh --watch 90
```

Inspects PCI binding, BAR0, MSI, power policy, device permissions, and (with `--watch`) readiness across idle unplug/replug.

## License

Kernel patch: `GPL-2.0-only`. Scripts and udev rule: `Apache-2.0`. See [NOTICE](../NOTICE).
