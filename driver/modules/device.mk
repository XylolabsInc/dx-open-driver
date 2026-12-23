# SPDX-License-Identifier: GPL-2.0
# Modified 2026-12-23 by Jiyong Youn (hletrd), Xylolabs Inc.: DX-M1 only.
# Makefile for DeepX AI accelerators config
#

export CONFIG_DX_AI_ACCEL_RT=m

ifeq ($(findstring m1,$(DEVICE)), m1)
export CONFIG_DX_AI_ACCEL_M1=y
export CONFIG_DX_AI_ACCEL_PCIE_DEEPX=m
    ifeq ($(PCIE),deepx)
    export CONFIG_DX_AI_ACCEL_PCIE_DEEPX=m
    else
    $(error ERROR: Not support sub-module 'make DEVICE=$(DEVICE) PCIE=[deepx]')
    endif
else
$(error ERROR: Not support device[$(DEVICE)] 'make DEVICE=m1')
endif
