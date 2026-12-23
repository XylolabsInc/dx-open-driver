#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-only
# Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc.
# Install dxm1-open through DKMS. Older driver trees are listed and kept; --remove-old deletes them.
# --dry-run prints the plan and changes nothing (no root needed).
set -euo pipefail
here=$(cd -- "$(dirname -- "$0")" && pwd)
kernel=$(uname -r)
name=dxm1-open
version=3.3.0
usr_src=${DXM1_USR_SRC:-/usr/src}  # changed by tests/install-plan.sh only
src=$usr_src/$name-$version
boot_conf=${DXM1_BOOT_CONF:-/etc/modprobe.d/dx_dma.conf}  # changed by tests/install-plan.sh only
remove_old=${DXM1_REMOVE_OLD:-0}  # set by install.sh --thunderbolt --remove-old
dry_run=0
for arg in "$@"; do
    case "$arg" in
        --remove-old) remove_old=1 ;;
        --dry-run) dry_run=1 ;;
        *) echo "Unknown option: $arg" >&2; exit 2 ;;
    esac
done

command -v dkms >/dev/null || { echo "Missing dkms" >&2; exit 1; }

# DKMS prints "NAME/VERSION, KERNEL, ARCH: STATE" or "NAME/VERSION: added".
status=$(dkms status 2>/dev/null || true)
versions() { awk -F'[,:/ ]+' -v p="$1" '$1 == p {print $2}' <<<"$status" | sort -uV; }
trees() {  # registered versions, and /usr/src folders with a version number that DKMS does not know
    local dir v
    { versions "$1"
      for dir in "$usr_src/$1"-*; do
          v=${dir#"$usr_src/$1-"}
          if [[ -d $dir && $v =~ ^[0-9]+(\.[0-9]+)*(-[0-9]+)?$ ]]; then echo "$v"; fi
      done; } | sort -uV
}
old=$(trees "$name" | grep -vxF "$version" || true)        # one version per line
vendor=$(trees dxrt-driver-dkms)
registered=$(versions "$name")
# DEEPX's package uses the same module names. With it installed, or with a note such as
# "(Differences between built and installed modules)", our modules may not be the ones in use.
installed=0
if grep -q "^$name/$version, $kernel, .*: installed\$" <<<"$status" &&
    ! grep -q "^dxrt-driver-dkms/[^,]*, $kernel, .*: installed" <<<"$status"; then
    installed=1
fi

newest=$(printf '%s\n' "$version" "$registered" | sort -V | tail -n 1)
if [[ $newest != "$version" && $remove_old -eq 0 ]]; then
    echo "$name $newest is newer than $version. DKMS installs the newest version at every boot," >&2
    echo "so $version would not stay. Take $newest out of DKMS first (dkms remove $name/$newest --all)," >&2
    echo "or use --remove-old. Nothing was changed." >&2
    exit 1
fi

# At boot, Linux loads dx_dma for the card, but nothing loads dxrt_driver without this line.
# DEEPX's package writes the same file. A file with other content is left alone.
boot_line="softdep dx_dma post: dxrt_driver"
set_boot_line() {
    if [[ -e $boot_conf || -L $boot_conf ]]; then
        if ! grep -qxF "$boot_line" "$boot_conf" 2>/dev/null; then
            echo "$boot_conf has other content and was not changed. To load dxrt_driver at boot, add this line to it:" >&2
            echo "  $boot_line" >&2
        fi
    elif [[ $dry_run -eq 1 ]]; then
        echo "Dry run: would write $boot_conf, which loads dxrt_driver at boot."
    elif (umask 022; echo "$boot_line" > "$boot_conf") 2>/dev/null; then
        echo "Wrote $boot_conf, which loads dxrt_driver at boot."
    else
        echo "WARNING: could not write $boot_conf. Without it, run modprobe dxrt_driver after a reboot." >&2
    fi
}

# The same version number with other source would stay in use unnoticed.
check_source() {
    local fresh
    if [[ ! -e $src ]]; then
        if ! grep -qxF "$version" <<<"$registered"; then return; fi
        # DKMS calls this state "broken" and removes nothing until the source is back.
        cat >&2 <<EOF
DKMS lists $name $version, but its source folder $src is missing. Nothing was changed.
Run these as root and install again:
  bash $here/prepare.sh $src
  dkms remove $name/$version --all
EOF
        exit 1
    fi
    if [[ ! -r $src || ! -x $src ]]; then return; fi  # a dry run without root
    fresh=$(mktemp -d "${TMPDIR:-/tmp}/dxm1-open-dkms.XXXXXXXX")
    bash "$here/prepare.sh" "$fresh"
    if diff -r "$fresh" "$src" >/dev/null 2>&1; then rm -rf "$fresh"; return; fi
    rm -rf "$fresh"
    echo "$src holds another build of $name $version. Nothing was changed." >&2
    echo "To replace it, run as root and install again:" >&2
    if grep -qxF "$version" <<<"$registered"; then echo "  dkms remove $name/$version --all" >&2; fi
    echo "  mv $src $src.old" >&2
    exit 1
}
if [[ $dry_run -eq 1 || $EUID -eq 0 ]]; then check_source; fi

if [[ -n $old$vendor ]]; then
    if [[ $remove_old -eq 1 ]]; then echo "--remove-old deletes these other driver versions:"; else echo "Other driver versions found. Their sources are kept:"; fi
    for v in $old; do echo "  $name $v ($usr_src/$name-$v)"; done
    for v in $vendor; do echo "  dxrt-driver-dkms $v ($usr_src/dxrt-driver-dkms-$v)"; done
    if [[ $remove_old -eq 0 ]]; then
        if [[ -n $(versions dxrt-driver-dkms) ]]; then
            echo "dxrt-driver-dkms is only taken out of DKMS, because it would replace these modules at the next boot."
        fi
        echo "Run with --remove-old to delete them."
    fi
fi
if [[ $installed -eq 1 ]]; then echo "$name $version is already installed for $kernel. The driver in use is not changed."; fi
if [[ $dry_run -eq 1 ]]; then
    if [[ $installed -eq 0 ]]; then echo "Dry run: would install $name $version for $kernel."; fi
    set_boot_line
    echo "Dry run: nothing was changed."
    exit 0
fi

test "$EUID" = 0 || { echo "Run as root" >&2; exit 1; }

# Runs only while the new driver is installed. A failure here is a warning: the driver in use does not depend on it.
tidy() {
    local v failed="" vendor_failed=""
    for v in $(versions dxrt-driver-dkms); do
        if ! dkms remove "dxrt-driver-dkms/$v" --all; then
            echo "WARNING: could not take dxrt-driver-dkms $v out of DKMS. It may replace these modules at the next boot." >&2
            vendor_failed+=" $v "
        fi
    done
    if [[ $remove_old -eq 0 ]]; then return; fi
    for v in $registered; do
        if [[ $v != "$version" ]] && ! dkms remove "$name/$v" --all; then
            echo "WARNING: could not take $name $v out of DKMS. Its source is kept." >&2
            failed+=" $v "
        fi
    done
    for v in $old; do
        if [[ $failed != *" $v "* ]]; then rm -rf "${usr_src:?}/$name-$v"; fi
    done
    for v in $vendor; do
        if [[ $vendor_failed != *" $v "* ]]; then rm -rf "${usr_src:?}/dxrt-driver-dkms-$v"; fi
    done
}
if [[ $installed -eq 1 ]]; then
    modprobe dxrt_driver
    set_boot_line
    tidy
    exit 0
fi

for cmd in modinfo depmod modprobe rmmod; do
    command -v "$cmd" >/dev/null || { echo "Missing $cmd" >&2; exit 1; }
done
test -d "/lib/modules/$kernel/build" || { echo "Install kernel headers for $kernel" >&2; exit 1; }

if command -v fuser >/dev/null 2>&1; then
    for dev in /dev/dxrt* /dev/dx_dma*; do
        if [[ -e $dev ]] && fuser "$dev" >/dev/null 2>&1; then
            echo "Active client holds $dev. Close all DX-M1 clients first." >&2
            exit 1
        fi
    done
fi

# What DKMS has installed for this kernel now: "NAME/VERSION", one per line.
active=$(awk -F, -v k=" $kernel" '/^(dxm1-open|dxrt-driver-dkms)\// && $2 == k && /: installed/ {print $1}' <<<"$status" | sort -u)
stage=$(mktemp -d "${TMPDIR:-/tmp}/dxm1-open-dkms.XXXXXXXX")
step=build
created=0  # this run made $src
added=0    # this run registered the version in DKMS
finish() {
    local rc=$? v
    rm -rf "$stage"
    if [[ $rc -eq 0 || $step == done ]]; then return; fi
    if [[ $step == build ]]; then
        if [[ $added -eq 1 ]]; then dkms remove "$name/$version" --all >/dev/null 2>&1 || true; fi
        if [[ $created -eq 1 ]]; then rm -rf "$src"; fi
        echo "Failed. The driver in use was not changed." >&2
        return
    fi
    echo "Failed after the driver in use was unloaded. See: dkms status" >&2
    if [[ -n $active ]]; then
        echo "To go back, as root:" >&2
        echo "  dkms uninstall $name/$version -k $kernel; dkms remove $name/$version --all" >&2
        for v in $active; do echo "  dkms install $v -k $kernel" >&2; done
        echo "  modprobe dxrt_driver" >&2
    fi
}
trap finish EXIT

# Build the new version while the old one still runs.
bash "$here/prepare.sh" "$stage"
if [[ ! -e $src ]]; then
    created=1
    cp -R "$stage" "$src"
    chmod -R u=rwX,go=rX "$src"
    chown -R root:root "$src"
fi
if ! grep -qxF "$version" <<<"$registered"; then
    added=1
    dkms add -m "$name" -v "$version"
fi
if ! grep -q "^$name/$version, $kernel, .*: built" <<<"$status"; then dkms build -m "$name" -v "$version" -k "$kernel"; fi

for mod in dxrt_driver dx_dma; do
    if [[ -d /sys/module/$mod ]]; then
        rmmod "$mod"
        step=switch
    fi
done
step=switch
# DKMS puts back modules that it archived when a second package was installed over the first, and
# then skips an install of the same module version. So the package installed last goes first
# ("Original modules exist"), and --force replaces what is left.
for entry in $(grep "Original modules" <<<"$status" | cut -d, -f1 | grep -xF "$active" || true) $active; do
    if dkms status "$entry" -k "$kernel" 2>/dev/null | grep ": installed" >/dev/null; then
        dkms uninstall "$entry" -k "$kernel"
    fi
done
dkms install -m "$name" -v "$version" -k "$kernel" --force
depmod -a "$kernel"
modprobe dxrt_driver
step=done
echo "$name $version is installed and loaded."
set_boot_line
tidy

dkms status -m "$name" || true
modinfo -n dx_dma dxrt_driver || true
ls -l /dev/dxrt* 2>/dev/null || true
