#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-only
# Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc.
# Check that every version line agrees and that driver/prepare.sh copies the committed source and no build output.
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

# A copy without network access, from a tree that holds build output.
mkdir "$tmp/repo" "$tmp/bin"
cp -R "$here/driver" "$here/NOTICE" "$tmp/repo/"
printf 'x' > "$tmp/repo/driver/modules/rt/dxrt_drv.o"
printf 'x' > "$tmp/repo/driver/modules/rt/.dxrt_drv.o.cmd"
for cmd in git curl wget; do
    printf '#!/bin/sh\necho "%s was called" >&2\nexit 1\n' "$cmd" > "$tmp/bin/$cmd"
    chmod +x "$tmp/bin/$cmd"
done
PATH="$tmp/bin:$PATH" bash "$tmp/repo/driver/prepare.sh" "$tmp/out"
for f in dkms.conf release.ver LICENSE COPYING NOTICE; do [[ -f $tmp/out/$f ]] || fail "prepare.sh left out $f"; done
[[ -z $(find "$tmp/out" -name '*.o' -o -name '*.cmd') ]] || fail "prepare.sh copied build output"
rm "$tmp/repo/driver/modules/rt/dxrt_drv.o" "$tmp/repo/driver/modules/rt/.dxrt_drv.o.cmd"
diff -r "$tmp/repo/driver/modules" "$tmp/out/modules" || fail "prepare.sh changed the source"
echo "ok prepare"
