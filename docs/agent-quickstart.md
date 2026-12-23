<!-- SPDX-License-Identifier: GPL-2.0-only
     Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. -->

# Set up dx-open-driver with a coding agent

Start Claude Code, Codex, Antigravity or another coding agent in an empty folder and paste this:

```text
Set up https://github.com/XylolabsInc/dx-open-driver for me.
1. Read its README.md, AGENTS.md and docs/agent-quickstart.md on GitHub first; the quickstart clones the repository itself.
2. Run the prerequisite checks and tell me what is missing before you install anything.
3. Follow the steps in docs/agent-quickstart.md with the release they name: apply the patches to a fresh copy of the upstream driver without installing anything.
4. Run the smoke test. It should end with:
   PACKAGE_VERSION="3.2.3"
5. Show me the real output, say whether it matches, and list what you installed and where.
Ask me before you use sudo, install or load a driver, or open a card.
```

Then ask for what you need, for example:

- "Build the two modules for my running kernel and show me where they are."
- "Install the driver, then read the firmware version of my card."

Installing needs root, a DX-M1 and every program that uses the card stopped. The agent asks before it does any of that. While cloning a release, git may warn that the tag "is not a commit"; that is harmless. [AGENTS.md](../AGENTS.md) has the rules for working on the code.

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
dkms status | grep -E '^(dxm1-open|dxrt-driver-dkms)'  # no output, or an older entry that install.sh replaces
lspci -d 1ff4:                                # needs the device: one line per DX-M1 card
```

On Ubuntu, `sudo apt install dkms git build-essential "linux-headers-$(uname -r)" kmod psmisc pciutils`
installs the missing tools. We test with card firmware 2.7.6 and 2.8.1; read it after
the install below.

Clone the `v0.1.2` release and DEEPX's upstream driver at its pinned
`v2.7.0` tag:

```sh
git clone --depth 1 --branch v2.7.0 https://github.com/DEEPX-AI/dx_rt_npu_linux_driver.git
export DX_SOURCE="$PWD/dx_rt_npu_linux_driver"
git clone --branch v0.1.2 --depth 1 https://github.com/XylolabsInc/dx-open-driver.git
cd dx-open-driver
```

Smoke test without root, a card or kernel headers. It copies the upstream
tree and applies the ten patches in `driver/patches/` with
`git apply --check --whitespace=error-all`, stopping at the first failure:

```sh
out=$(mktemp -d) && bash driver/prepare.sh "$out" && grep '^PACKAGE_VERSION' "$out/dkms.conf"
```

Expected output: `PACKAGE_VERSION="3.2.3"`. The patched tree is in the folder
`echo "$out"` prints; delete it when you are done.

Module build. It needs the headers for the running kernel, but no root and
no card:

```sh
out=$(mktemp -d) && bash driver/build.sh "$out" && (cd "$out" && ls *.ko)
```

Expected output: `dx_dma.ko` and `dxrt_driver.ko`, one per line. To build
for another installed kernel, pass its release as the second argument:
`bash driver/build.sh "$(mktemp -d)" KERNEL_RELEASE`. `make build OUT=DIR`
empties `DIR` and runs the same build.

Install and check (needs root and the device). If `fuser` prints a PID, stop
that client first; without `sudo` it misses other users' processes.

```sh
sudo fuser /dev/dxrt* /dev/dx_dma*
sudo env DX_SOURCE="$DX_SOURCE" ./install.sh
./install.sh --status   # module: dx_dma loaded, module: dxrt_driver loaded, then the /dev/dxrt* nodes
dx_open_rt --info       # from dx-open-runtime; firmware and device memory, e.g. fw=2.7.6
dx_open_rt --caps       # execution ABI and limits
dx_open_rt --dma-test   # 4 MiB bit-exact write_GB/s=... read_GB/s=...
```

Run the `dx_open_rt` checks only while nothing else uses the card. For a
Thunderbolt or USB4 enclosure, use `./install.sh --thunderbolt` and follow
[thunderbolt-linux/README.md](../thunderbolt-linux/README.md). Users other than
root need the [udev rule](../README.md#device-permissions). `install.sh` exits 1 when it
needs root or finds an active client and 2 on an unknown option. `--status`
needs no root and exits 0 with or without a card.

Common failures:

- `Run as root (sudo ./install.sh ...).` → run `sudo env DX_SOURCE="$DX_SOURCE" ./install.sh`.
- `Install kernel headers for <release>` (install) or `Kernel configuration is invalid.` (build) → `sudo apt install "linux-headers-$(uname -r)"`.
- `Active client holds /dev/dxrt0. Close all DX-M1 clients first.` → stop the PID from `sudo fuser /dev/dxrt0` and rerun.
- `Expected <DX_SOURCE>/modules/rt/dxrt_drv.c (DEEPX-AI/dx_rt_npu_linux_driver v2.7.0).` → point `DX_SOURCE` at a `v2.7.0` checkout.
- `Build directory must be empty` → pass a new `mktemp -d` directory.
- `EIO` on every client after a firmware timeout → [recover the card](../README.md#recover-from-eio); do not reload `dxrt_driver`.

Outputs:

- `driver/prepare.sh OUT` writes the patched `modules/` tree, `dkms.conf` and `release.ver` to `OUT`.
- `driver/build.sh OUT` adds `OUT/dx_dma.ko` and `OUT/dxrt_driver.ko`.
- `install.sh` puts the DKMS source in `/usr/src/dxm1-open-3.2.3` and the modules under `/lib/modules/$(uname -r)/updates/dkms/` (it prints their paths at the end). DKMS keeps its build log in `/var/lib/dkms/dxm1-open/3.2.3/build/make.log`. The device nodes are `/dev/dxrt*` and `/dev/dx_dma*`.
- Without `DX_SOURCE` or DEEPX's `/usr/src/dxrt-driver-dkms-2.7.0-2` tree, the scripts clone upstream into `${TMPDIR:-/tmp}/dx-upstream-v270.*` and delete it on exit.
