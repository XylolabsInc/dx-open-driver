#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-only
# Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc.
set -euo pipefail
here=$(cd -- "$(dirname -- "$0")" && pwd)
out=${1:?Pass an empty build directory}
upstream_url=${DX_UPSTREAM_URL:-https://github.com/DEEPX-AI/dx_rt_npu_linux_driver.git}
upstream_tag=${DX_UPSTREAM_TAG:-v2.7.1}
local_src=/usr/src/dxrt-driver-dkms-2.7.1-2
auto_fetch=${DX_AUTO_FETCH:-1}
tmp_src=""
cleanup() {
    if [[ -n $tmp_src && -d $tmp_src ]]; then
        rm -rf "$tmp_src"
    fi
}
trap cleanup EXIT

if [[ -n ${DX_SOURCE:-} ]]; then
    src=$DX_SOURCE
elif [[ $upstream_tag == v2.7.1 && -f $local_src/modules/rt/dxrt_drv.c ]]; then
    src=$local_src
elif [[ $auto_fetch != "0" ]]; then
    command -v git >/dev/null 2>&1 || {
        echo "Missing git to fetch upstream $upstream_url ($upstream_tag). Set DX_SOURCE=/path/to/dx_rt_npu_linux_driver." >&2
        exit 1
    }
    tmp_src=$(mktemp -d "${TMPDIR:-/tmp}/dx-upstream-v271.XXXXXXXX")
    echo "Fetching upstream dx_rt_npu_linux_driver ($upstream_tag)..." >&2
    git clone --depth 1 --branch "$upstream_tag" "$upstream_url" "$tmp_src" >/dev/null
    src=$tmp_src
else
    echo "Set DX_SOURCE=/path/to/dx_rt_npu_linux_driver ($upstream_tag) or enable DX_AUTO_FETCH=1." >&2
    exit 1
fi

test -f "$src/modules/rt/dxrt_drv.c" || {
    echo "Expected $src/modules/rt/dxrt_drv.c (DEEPX-AI/dx_rt_npu_linux_driver $upstream_tag)." >&2
    exit 1
}

mkdir -p "$out"
out=$(cd "$out" && pwd)
if [[ -n $(ls -A "$out") ]]; then
    echo "Build directory must be empty" >&2
    exit 1
fi
cp -R "$src/modules" "$out/"
for patch in "$here"/patches/*.patch; do
    git -C "$out" apply --check --whitespace=error-all "$patch"
    git -C "$out" apply "$patch"
done
cp "$here/dkms.conf" "$out/"
version=$(sed -n 's/^PACKAGE_VERSION="\(.*\)"$/\1/p' "$out/dkms.conf")
printf 'v%s\n' "$version" > "$out/release.ver"
cp "$out/release.ver" "$out/modules/pci_deepx/release.ver"
