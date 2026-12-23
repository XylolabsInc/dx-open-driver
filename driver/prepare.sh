#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-only
# Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc.
# Copy the DKMS source tree into an empty directory.
set -euo pipefail
here=$(cd -- "$(dirname -- "$0")" && pwd)
out=${1:?Pass an empty build directory}

mkdir -p "$out"
out=$(cd "$out" && pwd)
if [[ -n $(ls -A "$out") ]]; then
    echo "Build directory must be empty" >&2
    exit 1
fi
cp -R "$here/modules" "$here/dkms.conf" "$here/release.ver" "$here/LICENSE" "$here/COPYING" "$out/"
cp "$here/../NOTICE" "$out/"
# Leave out what a build inside driver/modules left behind.
find "$out/modules" \( -name '*.o' -o -name '*.ko' -o -name '*.mod' -o -name '*.mod.c' -o -name '.*.cmd' \
    -o -name 'Module.symvers' -o -name 'modules.order' -o -name '.module-common.o' \) -type f -delete
