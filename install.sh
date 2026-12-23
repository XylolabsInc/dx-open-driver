#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-only
# Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc.
# One-command DKMS installer and status helper for dx-open-driver (dxm1-open 3.3.0).
set -euo pipefail

HERE=$(cd -- "$(dirname -- "$0")" && pwd)
ACTION="install"
WITH_TB=0
TB_ARGS=(--no-bolt)
REMOVE_OLD=0
DRY_RUN=0

usage() {
    cat <<EOF
Usage: $(basename "$0") [--status | --uninstall | --dry-run] [--remove-old] [--thunderbolt [--enroll UUID | --authorize UUID]]

Options:
  --status          Print DKMS, loaded modules, and /dev/dxrt* status (no root required)
  --dry-run         List the driver versions found and what would happen; change nothing (no root required)
  --remove-old      Delete the other installed driver versions (default: list and keep them)
  --thunderbolt     Also install Thunderbolt/USB4 udev rules (defaults to --no-bolt; pass --enroll/--authorize UUID for boltctl)
  --enroll UUID     With --thunderbolt, permanently enroll enclosure UUID via boltctl
  --authorize UUID  With --thunderbolt, one-time authorize enclosure UUID via boltctl
  --uninstall       Unload dxrt_driver/dx_dma and delete every dxm1-open version, after listing them (requires root)
  -h, --help        Show this help
EOF
}

while [[ $# -gt 0 ]]; do
    case "$1" in
        --status) ACTION="status"; shift ;;
        --uninstall) ACTION="uninstall"; shift ;;
        --remove-old) REMOVE_OLD=1; shift ;;
        --dry-run) DRY_RUN=1; shift ;;
        --thunderbolt) WITH_TB=1; shift ;;
        --enroll|--authorize)
            WITH_TB=1
            TB_ARGS=("$1" "${2:?Missing enclosure UUID}")
            shift 2
            ;;
        -h|--help) usage; exit 0 ;;
        *) echo "Unknown option: $1" >&2; usage >&2; exit 2 ;;
    esac
done

show_status() {
    echo "kernel: $(uname -r)"
    if command -v dkms >/dev/null 2>&1; then
        # dkms status -m exits 0 with no output when the module is not registered.
        local entry
        entry=$(dkms status -m dxm1-open 2>/dev/null || true)
        if [[ -n $entry ]]; then
            printf '%s\n' "$entry"
        else
            echo "dkms: dxm1-open not installed"
        fi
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
    ls -l /dev/dx_dma* 2>/dev/null || true
    ls -l /dev/dxrt* 2>/dev/null || echo "devices: none (/dev/dxrt* absent)"
}

if [[ $ACTION == "status" ]]; then
    show_status
    exit 0
fi

if [[ $ACTION != install && $((REMOVE_OLD + DRY_RUN)) -gt 0 ]]; then
    echo "--remove-old and --dry-run belong to an install" >&2
    exit 2
fi
if [[ $DRY_RUN -eq 1 ]]; then
    if [[ $REMOVE_OLD -eq 1 ]]; then exec bash "$HERE/driver/install.sh" --dry-run --remove-old; fi
    exec bash "$HERE/driver/install.sh" --dry-run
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
    echo "Deleting these dxm1-open versions from DKMS and /usr/src:"
    { dkms status 2>/dev/null | grep "^dxm1-open/" || true; ls -d /usr/src/dxm1-open-* 2>/dev/null || true; } | sed "s/^/  /"
    if [[ -d /sys/module/dxrt_driver ]]; then rmmod dxrt_driver; fi
    if [[ -d /sys/module/dx_dma ]]; then rmmod dx_dma; fi
    while IFS=/ read -r pkg ver; do
        [[ -n $pkg && -n $ver ]] || continue
        dkms remove -m "$pkg" -v "$ver" --all
    done < <(dkms status 2>/dev/null | awk -F'[,:/ ]+' '$1 == "dxm1-open" {print $1 "/" $2}' | sort -u)
    rm -rf /usr/src/dxm1-open-*
    # Remove the boot line only if the file holds nothing else and DEEPX's package does not need it.
    conf=/etc/modprobe.d/dx_dma.conf
    left=$(dkms status 2>/dev/null || true)
    if [[ -f $conf && $(cat "$conf") == "softdep dx_dma post: dxrt_driver" ]] &&
        ! grep -q "^dxrt-driver-dkms/" <<<"$left" &&
        [[ $(dpkg-query -W -f '${db:Status-Status}' dxrt-driver-dkms 2>/dev/null || true) != installed ]]; then
        rm -f "$conf"
        echo "Removed $conf."
    fi
    echo "Removed dxm1-open."
    exit 0
fi

if [[ $WITH_TB -eq 1 ]]; then
    DXM1_REMOVE_OLD=$REMOVE_OLD bash "$HERE/thunderbolt-linux/setup-thunderbolt-linux.sh" "${TB_ARGS[@]}"
else
    if [[ $REMOVE_OLD -eq 1 ]]; then
        bash "$HERE/driver/install.sh" --remove-old
    else
        bash "$HERE/driver/install.sh"
    fi
fi
