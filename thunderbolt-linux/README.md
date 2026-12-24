<!-- SPDX-License-Identifier: Apache-2.0
     Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. -->

# DX-M1 over Thunderbolt 3/4 and USB4

Setup for a DX-M1 (`1ff4:0000` or `1ff4:0100`) in a PCIe-tunneling Thunderbolt or USB4 M.2
enclosure. It installs [`dxm1-open` 3.3.0](../driver/README.md), a udev rule
that gives the `dxnpu` group access (mode `0660`) and keeps the link out of
runtime power saving, and optionally authorizes the enclosure with `boltctl`.

## Install

Boot with the IOMMU enabled and these kernel options. The setup script warns
about any that are missing:

```text
pcie_aspm.policy=performance pcie_port_pm=off pci=realloc,hpmmiosize=64M,hpmmioprefsize=512M,hpbussize=0x20
```

If Secure Boot is on (`mokutil --sb-state`), [enroll the DKMS key](../README.md#secure-boot)
first. Otherwise the installer unloads the old driver and the new one can't load.

Find the enclosure UUID with `boltctl list`, stop all DX-M1 clients, and run
one of these from the repository root:

```sh
sudo ./install.sh --thunderbolt --enroll UUID     # trust the enclosure permanently
sudo ./install.sh --thunderbolt --authorize UUID  # authorize it once
sudo ./install.sh --thunderbolt                   # the tunnel is already authorized
```

The `--enroll` and `--authorize` forms need `bolt` installed. Add each user of
the card to `dxnpu` and log in again.

## Verify

```sh
./thunderbolt-linux/verify-thunderbolt-hotplug.sh
./thunderbolt-linux/verify-thunderbolt-hotplug.sh --watch 90
```

The script needs no root. It prints the PCI binding, BAR0, MSI, power policy
and device permissions. With `--watch SECONDS` it then waits up to SECONDS
for you to unplug and replug the idle enclosure, and checks that the device
binds again and reports `ready`. Pass a PCI address
such as `0000:05:00.0` when more than one DX-M1 is attached. Stop all clients
before unplugging the enclosure; after it comes back, clients must open the
device again.

The rule sets the group of `/dev/dxrt*` and `/dev/dx_dma*` to `dxnpu` for every card and overrides earlier site rules. Add your users to `dxnpu`, or set your own group with `:=` in a rule file that sorts before `99-`.

## License

Kernel driver: `GPL-2.0-only`. Scripts and udev rule: `Apache-2.0`. See [NOTICE](../NOTICE).
