# SPDX-License-Identifier: GPL-2.0-only
# Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc.

OUT ?= /tmp/dxm1-open-build

.PHONY: help build install install-thunderbolt status test test-driver uninstall

help:
	@echo "dx-open-driver targets:"
	@echo "  make install              Install dxm1-open DKMS driver (auto-fetches upstream v2.7.0 if DX_SOURCE unset)"
	@echo "  make install-thunderbolt  Install DKMS driver and Thunderbolt/USB4 udev rules"
	@echo "  make build                Build dx_dma.ko and dxrt_driver.ko into OUT=$(OUT)"
	@echo "  make status               Print DKMS, module, and /dev/dxrt* status"
	@echo "  make test                 Check install.sh --status and --dry-run against stub dkms commands"
	@echo "  make test-driver          Run driver regressions with kernel and PCI stubs"
	@echo "  make uninstall            Unload modules and remove dxm1-open DKMS registration"

build:
	rm -rf "$(OUT)" && mkdir -p "$(OUT)"
	bash driver/build.sh "$(OUT)"

install:
	sudo env DX_SOURCE="$(DX_SOURCE)" bash ./install.sh

install-thunderbolt:
	sudo env DX_SOURCE="$(DX_SOURCE)" bash ./install.sh --thunderbolt

status:
	bash ./install.sh --status

test:
	bash tests/install-status.sh
	bash tests/install-plan.sh

test-driver:
	DX_SOURCE="$(DX_SOURCE)" CC="$(CC)" python3 tests/driver-regressions.py

uninstall:
	sudo bash ./install.sh --uninstall
