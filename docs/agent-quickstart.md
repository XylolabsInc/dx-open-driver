<!-- SPDX-License-Identifier: GPL-2.0-only
     Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. -->

# Set up dx-open-driver with a coding agent

Give your coding agent this prompt:

```text
Set up https://github.com/XylolabsInc/dx-open-driver by following its docs/agent-quickstart.md
```

Start it in an empty folder.

## For the agent

- Ask the user before you use sudo, install or load a driver, or open a card.
- Read [README.md](../README.md) and [AGENTS.md](../AGENTS.md) first. The steps below clone the repository themselves; git may warn that the release tag "is not a commit", which is harmless.
- Run the prerequisite checks. If something is missing, tell the user and ask before you install it. If not, carry on without asking. Skip everything marked "needs the device" unless the user wants to use a card.
- Follow [Steps](#steps) with the release they name, as far as the smoke test. Stop there; the rest of the page is for later requests. The last output line should be:

  ```text
  ok prepare
  ```

- Show the user the real output, say whether it matches, and list what you installed and where.

## What to ask for next

- "Build the modules for my running kernel and show me where they are."
- "Install the driver, then read the firmware version of my card."

Installing needs root, a DX-M1 and every program that uses the card stopped. [AGENTS.md](../AGENTS.md) has the rules for working on the code.

## Steps

Check the host first. On a ready host each command prints what its comment
says. The smoke test needs only `git` and Bash, and also runs on macOS. Building
needs Linux, the headers and the tools; installing also needs the card.

```sh
uname -sm                                     # Linux x86_64 (tested: Ubuntu 26.04.1, Linux 7.0.0-48-generic)
uname -sr | awk '{split($2,v,"."); print ($1 == "Linux" && (v[1] > 6 || (v[1] == 6 && v[2] >= 12))) ? "kernel-ok" : "need Linux 6.12+"}'  # kernel-ok
test -d "/lib/modules/$(uname -r)/build" && echo headers-ok || echo "no kernel headers"            # headers-ok
for c in dkms git make gcc modprobe fuser lspci; do command -v "$c" >/dev/null || echo "missing $c"; done  # no output
df -Pk . | awk 'NR==2 {print ($4 >= 1048576) ? "disk-ok" : "need 1 GiB"}'                          # disk-ok
dkms status | grep -E '^(dxm1-open|dxrt-driver-dkms)'  # no output, or older versions, which install.sh keeps
lspci -d 1ff4:                                # needs the device: one line per DX-M1 card
```

On Ubuntu, `sudo apt install dkms git build-essential "linux-headers-$(uname -r)" kmod psmisc pciutils`
installs the missing tools. We ran 3.3.0 with card
firmware 2.8.1, and earlier releases also with 2.7.6.
Read the firmware version after the install below.

Clone the `v0.2.3` release. Nothing after this step needs the network:

```sh
git clone --branch v0.2.3 --depth 1 https://github.com/XylolabsInc/dx-open-driver.git
cd dx-open-driver
```

Smoke test without root, a card or kernel headers. It checks that the version
lines agree, that every object in the Kbuild files has a source and that the source
copies into an empty folder as DKMS gets it:

```sh
bash tests/source-tree.sh
```

Expected output: `ok versions`, `ok sources`, `ok prepare`.

Module build. It needs the headers for the running kernel, but no root and
no card:

```sh
out=$(mktemp -d) && bash driver/build.sh "$out" && (cd "$out" && ls *.ko)
```

Expected output: `dx_dma.ko` and `dxrt_driver.ko`, one per line. To build
for another installed kernel, pass its release as the second argument:
`bash driver/build.sh "$(mktemp -d)" KERNEL_RELEASE`. `build.sh` runs `make`
with `-j4`; set `JOBS` to change that. `make build OUT=DIR` empties `DIR` and
runs the same build.

Install and check (needs root and the device). If `fuser` prints a PID, stop
that client first; without `sudo` it misses other users' processes. If
`mokutil --sb-state` prints `SecureBoot enabled`, [enroll the DKMS key](https://github.com/XylolabsInc/xylo-npu-runtime/blob/main/docs/device-interface.md#secure-boot)
before `sudo ./install.sh`. Otherwise the installer unloads the old driver and
the new one can't load.

```sh
sudo fuser /dev/dxrt* /dev/dx_dma*
mokutil --sb-state        # if it prints SecureBoot enabled, enroll the key first
./install.sh --dry-run    # lists other driver versions, changes nothing
sudo ./install.sh
./install.sh --status   # dxm1-open/3.3.3 ... installed, both modules loaded, then the device nodes
dx_open_rt --info       # from xylo-npu-runtime; firmware and device memory, e.g. fw=2.7.6
dx_open_rt --caps       # execution ABI and limits
dx_open_rt --dma-test   # 4 MiB bit-exact write_GB/s=... read_GB/s=...
```

[`driver/dkms.conf`](../driver/dkms.conf) sets `AUTOINSTALL="yes"`, so DKMS
rebuilds the modules when a new kernel is installed. `install.sh` keeps the
sources of other `dxm1-open` and `dxrt-driver-dkms` versions; pass
`--remove-old` to delete them.

Run the `dx_open_rt` checks only while nothing else uses the card. For a
Thunderbolt or USB4 enclosure, use `./install.sh --thunderbolt` and follow the
[Thunderbolt and USB4 guide](https://github.com/XylolabsInc/xylo-npu-runtime/blob/main/docs/device-interface.md#thunderbolt-and-usb4). Users other than
root need the [udev rule](https://github.com/XylolabsInc/xylo-npu-runtime/blob/main/docs/device-interface.md#device-permissions). `install.sh` exits 1 when it
needs root or finds an active client and 2 on an unknown option. `--status`
needs no root and exits 0 with or without a card.

Common failures:

- `Run as root (sudo ./install.sh ...).` → run `sudo ./install.sh`.
- `Install kernel headers for <release>` (install) or `Kernel configuration is invalid.` (build) → `sudo apt install "linux-headers-$(uname -r)"`.
- `Active client holds /dev/dxrt0. Close all DX-M1 clients first.` → stop the PID from `sudo fuser /dev/dxrt0` and rerun.
- `/usr/src/dxm1-open-3.3.3 holds another build of dxm1-open 3.3.3` or `its source folder ... is missing` → run the commands that the installer prints, then install again.
- `Build directory must be empty` → pass a new `mktemp -d` directory.
- `modprobe` refuses the modules and `mokutil --sb-state` says `SecureBoot enabled` → [enroll the DKMS key](https://github.com/XylolabsInc/xylo-npu-runtime/blob/main/docs/device-interface.md#secure-boot), then run `sudo ./install.sh` again.
- `EIO` on every client after a firmware timeout → [recover the card](https://github.com/XylolabsInc/xylo-npu-runtime/blob/main/docs/troubleshooting.md#recover-a-fenced-device); do not reload `dxrt_driver`.

Outputs:

- `driver/prepare.sh OUT` copies `modules/`, `dkms.conf`, `release.ver` and the license files to `OUT`.
- `driver/build.sh OUT` adds `OUT/dx_dma.ko` and `OUT/dxrt_driver.ko`.
- `install.sh` puts the DKMS source in `/usr/src/dxm1-open-3.3.3` and the modules under `/lib/modules/$(uname -r)/updates/dkms/` (it prints their paths at the end). DKMS keeps its build log in `/var/lib/dkms/dxm1-open/3.3.3/build/make.log`. It writes `/etc/modprobe.d/dx_dma.conf` if that file is missing. The device nodes are `/dev/dxrt*`; a debug build also creates `/dev/dx_dma*`.
