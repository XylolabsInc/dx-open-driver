#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-only
# Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc.
# One-command DKMS installer and status helper for dx-open-driver (dxm1-open 3.2.2).
set -euo pipefail

HERE=$(cd -- "$(dirname -- "$0")" && pwd)
ACTION="install"
WITH_TB=0

usage() {
    cat <<EOF
Usage: $(basename "$0") [--status | --uninstall] [--thunderbolt]

Options:
  --status        Print DKMS, loaded modules, and /dev/dxrt* status (no root required)
  --thunderbolt   Also install Thunderbolt/USB4 udev rules after DKMS install
  --uninstall     Unload dxrt_driver/dx_dma and remove dxm1-open DKMS registration (requires root)
  -h, --help      Show this help

Environment:
  DX_SOURCE       Optional local checkout of DEEPX-AI/dx_rt_npu_linux_driver (v2.7.0).
                  If omitted, v2.7.0 is fetched automatically unless DX_AUTO_FETCH=0.
EOF
}

while [[ $# -gt 0 ]]; do
    case "$1" in
        --status) ACTION="status"; shift ;;
        --uninstall) ACTION="uninstall"; shift ;;
        --thunderbolt) WITH_TB=1; shift ;;
        -h|--help) usage; exit 0 ;;
        *) echo "Unknown option: $1" >&2; usage >&2; exit 2 ;;
    esac
done

show_status() {
    echo "kernel: $(uname -r)"
    if command -v dkms >/dev/null 2>&1; then
        dkms status -m dxm1-open 2>/dev/null || echo "dkms: dxm1-open not installed"
    else
        echo "dkms: not found"
    fi
    for mod in dx_dma dxrt_driver; do
        if [[ -d /sys/module/$mod ]]; then
            echo "module: $mod loaded"
        else
            echo "module: $mod not loaded"
        fi
    done
    ls -l /dev/dxrt* /dev/dx_dma* 2>/dev/null || echo "devices: none (/dev/dxrt* absent)"
}

if [[ $ACTION == "status" ]]; then
    show_status
    exit 0
fi

test "$EUID" -eq 0 || { echo "Run as root (sudo $0 ...)." >&2; exit 1; }

if [[ $ACTION == "uninstall" ]]; then
    if command -v fuser >/dev/null 2>&1; then
        for dev in /dev/dxrt* /dev/dx_dma*; do
            if [[ -e $dev ]] && fuser "$dev" >/dev/null 2>&1; then
                echo "Active client holds $dev. Stop DX-M1 clients first." >&2
                exit 1
            fi
        done
    fi
    if [[ -d /sys/module/dxrt_driver ]]; then rmmod dxrt_driver; fi
    if [[ -d /sys/module/dx_dma ]]; then rmmod dx_dma; fi
    while IFS=/ read -r pkg ver; do
        [[ -n $pkg && -n $ver ]] || continue
        dkms remove -m "$pkg" -v "$ver" --all
    done < <(dkms status 2>/dev/null | awk -F'[,:/ ]+' '$1 == "dxm1-open" {print $1 "/" $2}' | sort -u)
    rm -rf /usr/src/dxm1-open-*
    echo "Removed dxm1-open."
    exit 0
fi

bash "$HERE/driver/install.sh"
if [[ $WITH_TB -eq 1 ]]; then
    bash "$HERE/thunderbolt-linux/setup-thunderbolt-linux.sh"
fi
