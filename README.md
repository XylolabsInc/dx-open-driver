<!-- SPDX-License-Identifier: GPL-2.0-only
     Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. -->

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="https://raw.githubusercontent.com/XylolabsInc/dx-open-runtime/main/assets/xylolabs-lockup-dark.svg">
    <img src="https://raw.githubusercontent.com/XylolabsInc/dx-open-runtime/main/assets/xylolabs-lockup.svg" alt="Xylolabs" width="320">
  </picture>
</p>

<h1 align="center">dx-open-driver: Linux driver for the DEEPX DX-M1 NPU</h1>

<p align="center">
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-GPL--2.0--only-555555" alt="GPL-2.0-only license"></a>
  <img src="https://img.shields.io/badge/language-Shell-007ec6" alt="Language Shell">
  <a href="https://huggingface.co/collections/Xylolabs/deepx-npu-6b1e5fb272765c22db796cf5"><img src="https://img.shields.io/badge/Hugging%20Face-collection-ffbf00" alt="Hugging Face collection"></a>
  <a href="docs/README.md"><img src="https://img.shields.io/badge/docs-read-007ec6" alt="Documentation"></a>
</p>

Linux kernel driver for the DEEPX DX-M1, packaged for DKMS as `dxm1-open` 3.2.3.
It patches DEEPX's public [dx_rt_npu_linux_driver v2.7.0](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/tree/v2.7.0)
and builds the `dx_dma` and `dxrt_driver` modules. DEEPX's `libdxrt.so` keeps
working, and [dx-open-runtime](https://github.com/XylolabsInc/dx-open-runtime)
uses the extra execution ioctls.

## How to start with agents

Start Claude Code, Codex, Antigravity or another coding agent in an empty folder and paste this:

```text
Set up https://github.com/XylolabsInc/dx-open-driver for me.
1. Read its README.md and AGENTS.md on GitHub first; the quickstart clones the repository itself.
2. Run the prerequisite checks and tell me what is missing before you install anything.
3. Follow "Quickstart (for agents)" in the README with the release it names: apply the patches to a fresh copy of the upstream driver without installing anything.
4. Run the smoke test. It should end with:
   PACKAGE_VERSION="3.2.2"
5. Show me the real output, say whether it matches, and list what you installed and where.
Ask me before you use sudo, install or load a driver, or open a card.
```

Then ask for what you need, for example:

- "Build the two modules for my running kernel and show me where they are."
- "Install the driver, then read the firmware version of my card."

Installing needs root, a DX-M1 and every program that uses the card stopped. The agent asks before it does any of that. While cloning a release, git may warn that the tag "is not a commit"; that is harmless. [AGENTS.md](AGENTS.md) has the rules for working on the code.

## Quickstart (for agents)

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
lspci -d 1ff4:0100                            # needs the device: one line per DX-M1 card
```

On Ubuntu, `sudo apt install dkms git build-essential "linux-headers-$(uname -r)" kmod psmisc pciutils`
installs the missing tools. We test with card firmware 2.7.6; read it after
the install below.

Clone the `v0.1.1` release and DEEPX's upstream driver at its pinned
`v2.7.0` tag:

```sh
git clone --depth 1 --branch v2.7.0 https://github.com/DEEPX-AI/dx_rt_npu_linux_driver.git
export DX_SOURCE="$PWD/dx_rt_npu_linux_driver"
git clone --branch v0.1.1 --depth 1 https://github.com/XylolabsInc/dx-open-driver.git
cd dx-open-driver
```

Smoke test without root, a card or kernel headers. It copies the upstream
tree and applies the nine patches in `driver/patches/` with
`git apply --check --whitespace=error-all`, stopping at the first failure:

```sh
out=$(mktemp -d) && bash driver/prepare.sh "$out" && grep '^PACKAGE_VERSION' "$out/dkms.conf"
```

Expected output: `PACKAGE_VERSION="3.2.2"`. The patched tree is in the folder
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
[thunderbolt-linux/README.md](thunderbolt-linux/README.md). Users other than
root need the [udev rule](#device-permissions). `install.sh` exits 1 when it
needs root or finds an active client and 2 on an unknown option. `--status`
needs no root and exits 0 with or without a card.

Common failures:

- `Run as root (sudo ./install.sh ...).` → run `sudo env DX_SOURCE="$DX_SOURCE" ./install.sh`.
- `Install kernel headers for <release>` (install) or `Kernel configuration is invalid.` (build) → `sudo apt install "linux-headers-$(uname -r)"`.
- `Active client holds /dev/dxrt0. Close all DX-M1 clients first.` → stop the PID from `sudo fuser /dev/dxrt0` and rerun.
- `Expected <DX_SOURCE>/modules/rt/dxrt_drv.c (DEEPX-AI/dx_rt_npu_linux_driver v2.7.0).` → point `DX_SOURCE` at a `v2.7.0` checkout.
- `Build directory must be empty` → pass a new `mktemp -d` directory.
- `EIO` on every client after a firmware timeout → [recover the card](#recover-from-eio); do not reload `dxrt_driver`.

The paths below use the DKMS version built by this branch.

Outputs:

- `driver/prepare.sh OUT` writes the patched `modules/` tree, `dkms.conf` and `release.ver` to `OUT`.
- `driver/build.sh OUT` adds `OUT/dx_dma.ko` and `OUT/dxrt_driver.ko`.
- `install.sh` puts the DKMS source in `/usr/src/dxm1-open-3.2.3` and the modules under `/lib/modules/$(uname -r)/updates/dkms/` (it prints their paths at the end). DKMS keeps its build log in `/var/lib/dkms/dxm1-open/3.2.3/build/make.log`. The device nodes are `/dev/dxrt*` and `/dev/dx_dma*`.
- Without `DX_SOURCE` or DEEPX's `/usr/src/dxrt-driver-dkms-2.7.0-2` tree, the scripts clone upstream into `${TMPDIR:-/tmp}/dx-upstream-v270.*` and delete it on exit.

### Slow start (for humans)

This repository patches DEEPX's v2.7.0 driver and installs it with DKMS, so
the modules are rebuilt when the kernel is upgraded. You need the card,
Linux 6.12 or newer and headers for the running kernel.

1. `sudo apt install dkms git build-essential "linux-headers-$(uname -r)" kmod psmisc pciutils` installs the build tools.
2. Stop every program that uses the card, then run `sudo ./install.sh` in a clone. It fetches upstream v2.7.0, applies the patches, removes any older `dxm1-open` or DEEPX `dxrt-driver-dkms` entry with its `/usr/src` tree, and loads the driver.
3. `./install.sh --status` shows the kernel, the DKMS entry, the loaded modules and the device nodes.
4. Add the [udev rule](#device-permissions) below if normal users will open the card, then read the firmware version with `dx_open_rt --info` from [dx-open-runtime](https://github.com/XylolabsInc/dx-open-runtime).

Enclosures: [thunderbolt-linux/README.md](thunderbolt-linux/README.md). Patches and build variables: [driver/README.md](driver/README.md).

## Device permissions

The device nodes are created with mode `0660` and owner `root`, so other users
need a udev rule. This one gives the `dxnpu` group access:

```sh
sudo groupadd -f --system dxnpu
sudo usermod -aG dxnpu "$USER"
sudo tee /etc/udev/rules.d/99-dxm1.rules >/dev/null <<'EOF'
SUBSYSTEM=="dxrt", KERNEL=="dxrt[0-9]*", GROUP:="dxnpu", MODE:="0660"
SUBSYSTEM=="dx_dma", KERNEL=="dx_dma[0-9]*", GROUP:="dxnpu", MODE:="0660"
EOF
sudo udevadm control --reload-rules
sudo udevadm trigger --action=change --subsystem-match=dxrt
sudo udevadm trigger --action=change --subsystem-match=dx_dma
```

Log in again for the new group to apply.

## Uninstall

```sh
sudo ./install.sh --uninstall
```

## Recover from `EIO`

When a firmware reply times out, the driver fences the card and every client
gets `EIO`. Stop all clients and run:

```sh
sudo "$(command -v dx_open_rt)" --recover
```

Don't reload `dxrt_driver` instead: that skips the DMA reset and firmware
reboot. See [recovery and reset](docs/recovery-and-reset.md).

## ABI versions

| dxm1-open | Execution ABI | dx-open-runtime |
| --- | --- | --- |
| 3.0.0 | 3 (`EXEC_SYNC`, `EXEC_BATCH`) | Synchronous |
| 3.1.0 | 3 (lower dispatch latency) | Synchronous |
| 3.2.2–3.2.3 | 3 + ABI 4 (`FAST_CAPS_V2`, `EXEC_SUBMIT`/`EXEC_WAIT`, `EXEC_CHAIN`) | Synchronous `Session` by default; opt-in `--async-reap`, `Session::run_chain`, and `dx_uapi` probes |

## Documentation

[docs/README.md](docs/README.md) covers the ioctls and module parameters,
DMA buffers, recovery, test results and licensing. The
[dx-open-suite](https://github.com/XylolabsInc/dx-open-suite) repository
builds the driver together with the runtime and compiler.

## License

`driver/`: [GPL-2.0-only](LICENSE). `thunderbolt-linux/`: Apache-2.0. Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. Upstream attribution: [NOTICE](NOTICE).

## Trademarks

Independent community project; not affiliated with, endorsed by, or sponsored by DEEPX Co., Ltd. DEEPX and DX-M1 are trademarks or registered trademarks of DEEPX Co., Ltd.
