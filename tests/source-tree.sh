#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-only
# Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc.
# Check that every version line agrees and that every object in the Kbuild files has a source,
# and that driver/prepare.sh copies driver/modules without build output and without the network.
set -euo pipefail
here=$(cd -- "$(dirname -- "$0")/.." && pwd)
tmp=$(mktemp -d "${TMPDIR:-/tmp}/dxm1-open-test.XXXXXXXX")
trap 'rm -rf "$tmp"' EXIT
fail() { echo "FAIL $*" >&2; exit 1; }

version=$(sed -n 's/^PACKAGE_VERSION="\(.*\)"/\1/p' "$here/driver/dkms.conf")
for f in driver/release.ver driver/modules/pci_deepx/release.ver; do
    [[ $(cat "$here/$f") == "v$version" ]] || fail "$f: want v$version"
done
grep -qx "version=$version" "$here/driver/install.sh" || fail "driver/install.sh: want version=$version"
echo "ok versions"

for dir in pci_deepx rt; do
    for obj in $(sed 's/#.*//' "$here/driver/modules/$dir/Kbuild" | grep -oE '[A-Za-z0-9_-]+\.o' | sort -u); do
        case $obj in dx_dma.o|dxrt_driver.o) continue ;; esac  # the modules themselves
        [[ -f $here/driver/modules/$dir/${obj%.o}.c ]] || fail "driver/modules/$dir: no source for $obj"
    done
done
echo "ok sources"

mkdir "$tmp/repo" "$tmp/bin"
cp -R "$here/driver" "$here/NOTICE" "$tmp/repo/"
built=(x.o x.ko x.mod x.mod.c .x.o.cmd .module-common.o Module.symvers modules.order)
for f in "${built[@]}"; do printf 'x' > "$tmp/repo/driver/modules/rt/$f"; done
for cmd in git curl wget; do
    printf '#!/bin/sh\necho "%s was called" >&2\nexit 1\n' "$cmd" > "$tmp/bin/$cmd"
    chmod +x "$tmp/bin/$cmd"
done
PATH="$tmp/bin:$PATH" bash "$tmp/repo/driver/prepare.sh" "$tmp/out"
for f in dkms.conf release.ver LICENSE COPYING NOTICE; do [[ -f $tmp/out/$f ]] || fail "prepare.sh left out $f"; done
for f in "${built[@]}"; do [[ ! -e $tmp/out/modules/rt/$f ]] || fail "prepare.sh copied $f"; done
for f in $(cd "$here/driver/modules" && find . -name '*.[ch]' ! -name '*.mod.c' -o -name '*.inc' -o -name Kbuild -o -name Makefile -o -name '*.mk' -o -name '*.ver'); do
    cmp -s "$here/driver/modules/$f" "$tmp/out/modules/$f" || fail "prepare.sh changed or left out $f"
done
echo "ok prepare"
