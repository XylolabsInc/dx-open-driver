#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-only
# Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc.
# Check the DKMS line and the device nodes of `install.sh --status` with stub commands on PATH (no root, no card).
set -euo pipefail
here=$(cd -- "$(dirname -- "$0")/.." && pwd)
stub=$(mktemp -d "${TMPDIR:-/tmp}/dxm1-open-test.XXXXXXXX")
trap 'rm -rf "$stub"' EXIT

check() {
    local name=$1 path=$2 want=$3 got
    got=$(PATH="$path" BASH_ENV='' "$BASH" "$here/install.sh" --status | sed -n 2p)
    if [[ $got != "$want" ]]; then
        echo "FAIL $name: got '$got', want '$want'" >&2
        exit 1
    fi
    echo "ok $name"
}

mkdir "$stub/empty" "$stub/installed" "$stub/none"
# `dkms status -m` prints nothing and exits 0 for a module that is not registered.
printf '#!/bin/sh\nexit 0\n' > "$stub/empty/dkms"
printf '#!/bin/sh\necho "dxm1-open/3.3.0, 7.0.0-48-generic, x86_64: installed"\n' > "$stub/installed/dkms"
chmod +x "$stub/empty/dkms" "$stub/installed/dkms"
for cmd in dirname uname ls; do
    ln -s "$(command -v "$cmd")" "$stub/none/$cmd"
done

# `ls` fails if one of two patterns matches nothing, so --status asks for them one by one.
devices() {  # NAME "NODES THAT EXIST" WANT: the lines after the two module lines
    local name=$1 nodes=$2 want=$3 got
    # The shell expands the patterns first, so the stub ignores the nodes of this PC.
    cat > "$stub/empty/ls" <<EOF
#!/bin/sh
rc=0
for p in /dev/dxrt /dev/dx_dma; do
    case "\$*" in *"\$p"*) ;; *) continue ;; esac
    n=0
    for d in $nodes; do case \$d in "\$p"*) echo "\$d"; n=1 ;; esac; done
    [ \$n = 1 ] || rc=2
done
exit \$rc
EOF
    chmod +x "$stub/empty/ls"
    got=$(PATH="$stub/empty:$PATH" BASH_ENV='' "$BASH" "$here/install.sh" --status | sed 1,4d)
    rm "$stub/empty/ls"
    if [[ $got != "$want" ]]; then echo "FAIL $name: got '$got', want '$want'" >&2; exit 1; fi
    echo "ok $name"
}
devices only-dxrt /dev/dxrt0 /dev/dxrt0
devices both-nodes "/dev/dxrt0 /dev/dx_dma0" $'/dev/dx_dma0\n/dev/dxrt0'
devices only-dx-dma /dev/dx_dma0 $'/dev/dx_dma0\ndevices: none (/dev/dxrt* absent)'
devices no-nodes "" "devices: none (/dev/dxrt* absent)"

check not-installed "$stub/empty:$PATH" "dkms: dxm1-open not installed"
check installed "$stub/installed:$PATH" "dxm1-open/3.3.0, 7.0.0-48-generic, x86_64: installed"
check no-dkms "$stub/none" "dkms: not found"
