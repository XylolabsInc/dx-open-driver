#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-only
# Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc.
# Check what `install.sh --dry-run` lists, with a stub dkms and an empty source folder (no root, no card).
set -euo pipefail
here=$(cd -- "$(dirname -- "$0")/.." && pwd)
tmp=$(mktemp -d "${TMPDIR:-/tmp}/dxm1-open-test.XXXXXXXX")
trap 'rm -rf "$tmp"' EXIT
version=$(sed -n 's/^PACKAGE_VERSION="\(.*\)"/\1/p' "$here/driver/dkms.conf")
mkdir "$tmp/bin"
printf '#!/bin/sh\n[ "$1" = status ] || { echo "dkms $*" >> "%s/calls"; exit 0; }\ncat "%s/status"\n' "$tmp" "$tmp" > "$tmp/bin/dkms"
chmod +x "$tmp/bin/dkms"

run() {  # STATUS_TEXT "SOURCE FOLDERS" [OPTIONS]: sets out and rc
    local text=$1 dirs=$2 d
    shift 2
    rm -rf "$tmp/src"
    mkdir "$tmp/src"
    for d in $dirs; do
        if [[ $d == "dxm1-open-$version" ]]; then bash "$here/driver/prepare.sh" "$tmp/src/$d"; else mkdir "$tmp/src/$d"; fi
    done
    if [[ -n ${edit:-} ]]; then echo x >> "$tmp/src/dxm1-open-$version/dkms.conf"; fi
    printf '%s' "$text" > "$tmp/status"
    rc=0
    out=$(PATH="$tmp/bin:$PATH" DXM1_REMOVE_OLD=0 DXM1_USR_SRC="$tmp/src" DXM1_BOOT_CONF="$tmp/dx_dma.conf" bash "$here/install.sh" --dry-run "$@" 2>&1) || rc=$?
    for d in $dirs; do [[ -d $tmp/src/$d ]] || { echo "FAIL: $d was deleted" >&2; exit 1; }; done
    [[ ! -e $tmp/calls ]] || { echo "FAIL: dkms was called: $(cat "$tmp/calls")" >&2; exit 1; }
}
has() { grep -qF -- "$2" <<<"$out" || { echo "FAIL $1: no '$2' in: $out" >&2; exit 1; }; }
hasnt() { if grep -qF -- "$2" <<<"$out"; then echo "FAIL $1: '$2' in: $out" >&2; exit 1; fi; }
code() { [[ $rc -eq $2 ]] || { echo "FAIL $1: exit $rc, want $2: $out" >&2; exit 1; }; echo "ok $1"; }

k="$(uname -r), x86_64"
run "" ""
has clean "would install dxm1-open $version"; hasnt clean "versions found"; code clean 0
run "dxm1-open/3.1.0, $k: built
dxm1-open/3.2.2, $k: installed
" "dxm1-open-3.0.0 dxm1-open-3.1.0 dxm1-open-3.2.2"
for v in 3.0.0 3.1.0 3.2.2; do has keeps-old "dxm1-open $v"; done
has keeps-old "sources are kept"; has keeps-old "--remove-old to delete"; code keeps-old 0
run "dxm1-open/3.2.2, $k: installed
" "dxm1-open-3.2.2" --remove-old
has lists-deletion "--remove-old deletes"; has lists-deletion "dxm1-open 3.2.2"; code lists-deletion 0
run "dxrt-driver-dkms/2.7.0-2, $k: installed
" "dxrt-driver-dkms-2.7.0-2"
has vendor-package "dxrt-driver-dkms 2.7.0-2"; has vendor-package "only taken out of DKMS"; code vendor-package 0
run "dxm1-open/99.0.0, $k: built
" "dxm1-open-99.0.0"
has newer-version "99.0.0 is newer than $version"; has newer-version "Nothing was changed"; code newer-version 1
run "dxm1-open/$version, $k: installed
dxm1-open/3.2.2, $k: built
" "dxm1-open-$version dxm1-open-3.2.2"
has same-version "already installed"; has same-version "sources are kept"; code same-version 0
run "dxm1-open/$version, $k: installed
dxm1-open/3.2.2, $k: built
" "dxm1-open-$version dxm1-open-3.2.2" --remove-old
has same-version-remove-old "--remove-old deletes"; has same-version-remove-old "dxm1-open 3.2.2"; code same-version-remove-old 0
run "dxm1-open/$version, $k: installed
dxrt-driver-dkms/2.7.1-1, $k: installed
" "dxm1-open-$version dxrt-driver-dkms-2.7.1-1"
has vendor-on-top "would install dxm1-open $version"; code vendor-on-top 0
run "dxm1-open/$version, $k: installed (Differences between built and installed modules)
" "dxm1-open-$version"
has replaced-modules "would install dxm1-open $version"; code replaced-modules 0
run "dxm1-open/$version, 6.12.0-1-generic, x86_64: installed
" "dxm1-open-$version"
has other-kernel "would install dxm1-open $version"; code other-kernel 0
run "dxm1-open/3.2.2, $k: installed
" "dxm1-open-3.2.2 dxm1-open-backup dxm1-open-99.0.0"
hasnt unknown-folders "backup"; has unknown-folders "dxm1-open 99.0.0"; code unknown-folders 0
edit=1
run "dxm1-open/$version, $k: installed
" "dxm1-open-$version"
has other-source "holds another build"; has other-source "dkms remove dxm1-open/$version --all"; hasnt other-source "already installed"; code other-source 1
run "" "dxm1-open-$version"
has other-source-unregistered "mv $tmp/src/dxm1-open-$version"; hasnt other-source-unregistered "dkms remove"; code other-source-unregistered 1
edit=
run "dxm1-open/$version: broken
" ""
has source-missing "is missing"; has source-missing "prepare.sh $tmp/src/dxm1-open-$version"; code source-missing 1

line="softdep dx_dma post: dxrt_driver"
run "" ""
has boot-line-missing "would write $tmp/dx_dma.conf"; [[ ! -e $tmp/dx_dma.conf ]] || { echo "FAIL boot-line-missing: dry run wrote it" >&2; exit 1; }; code boot-line-missing 0
echo "$line" > "$tmp/dx_dma.conf"
run "" ""
hasnt boot-line-there "dx_dma.conf"; code boot-line-there 0
echo "options dx_dma x=1" > "$tmp/dx_dma.conf"
run "" ""
has boot-line-other "was not changed"; has boot-line-other "  $line"; [[ $(cat "$tmp/dx_dma.conf") == "options dx_dma x=1" ]] || { echo "FAIL boot-line-other: file changed" >&2; exit 1; }; code boot-line-other 0
