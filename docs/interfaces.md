<!-- SPDX-License-Identifier: GPL-2.0-only
     Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. -->

# Driver interfaces

Character device: `/dev/dxrtN`. Legacy `DXRT_IOCTL_MESSAGE` (`0x40184400`) carries `IDENTIFY`, `SCHEDULE`, transfers, buffer registration, request submit/read, and `RECOVERY`. Fast ioctls share the same fd. [Upstream `dxrt_drv.h`](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/blob/v2.7.1/modules/include/dxrt_drv.h), [patch 0002](../driver/patches/0002-dxm1-exec.patch).

## Execution ABI

Defined in patched `modules/include/dx_fast.h` (mirrored in [dx-open-runtime](https://github.com/XylolabsInc/dx-open-runtime)). `EXEC_SYNC`, `EXEC_BATCH`, `EXEC_SUBMIT`, and `EXEC_WAIT` take an integer slot; capability, plan, and chain calls take struct pointers.

| ioctl | Request | Contract |
| --- | --- | --- |
| `FAST_CAPS` | `0x80184440` | ABI 3: up to 32 graphs/plan, 1,024 slots, 1 MiB mapping (results included), max 2,000 µs spin, 3 channels on DX-M1 |
| `FAST_PLAN` | `0x43284441` | Install plan (offsets, extents, I/O selection, spin budget) |
| `EXEC_SYNC` | `0x4442` | Run one graph synchronously |
| `EXEC_BATCH` | `0x4443` | Run independent graphs with one shared input; publish results in plan order |
| `FAST_CAPS_V2` | `0x80184444` | ABI 4: feature bits, mapping cap, SG byte/block caps, chain length |
| `EXEC_SUBMIT` | `0x4445` | Finish H2D, post up to 3 graphs, return |
| `EXEC_WAIT` | `0x4446` | Match submitted slot, retire replies, refill batch, finish D2H, publish results |
| `EXEC_CHAIN` | `0x40244447` | Run 2 to 8 single-graph plans in sequence with intermediates in device memory |

ABI 3 always advertises the 1 MiB cap. ABI 4 is optional (bits 0, 1, 2 = async, polled SG, chains; stay on ABI 3 on `EINVAL`, `ENOTTY`, or `EOPNOTSUPP`; bit 1 sets only when `fast_opt` bit 9 is set and effective SG block cap `> 0`; [patch 0009](../driver/patches/0009-dxm1-v32-reclaim-hardening.patch), [patch 0005](../driver/patches/0005-dxm1-v32-abi3-cap-sg-blocks.patch)).

Only one job may be outstanding per file (`EBUSY` on plan update, another exec, or scheduler delete; `EINVAL` on a mismatched wait slot leaves the job intact). Read 40-byte result records in page 0 only after completion; device-wide `req_id` and per-session matching handle out-of-order replies.

Fast execution requires the V1 inference queue. With V2 selected, fast ioctls and the fast mapping return `EOPNOTSUPP`.

Chains inspect every plan before DMA: the producer sets `SKIP_OUT`, the consumer sets `SKIP_IN`, interior steps set both, and each link requires matching offset, byte count, and tensor layout ([patch 0004](../driver/patches/0004-dxm1-v32-window-async-pdma.patch), [patch 0007](../driver/patches/0007-dxm1-v32-no-lockout.patch)).

## Sysfs

[verify-thunderbolt-hotplug.sh](../thunderbolt-linux/verify-thunderbolt-hotplug.sh) reads PCI binding and `/sys/bus/pci/devices/<BDF>/` (`resource`, `msi_irqs`, `current_link_speed`, `current_link_width`, `power/control`, `power/runtime_status`, `d3cold_allowed`), and waits for `ready` in `/sys/class/dxrt/dxrtN/recovery/link_state`. That group also exposes read-only `recovery_count`, `recovery_fail_count`, `last_recovery_jiffies`, `last_recovery_reason`, and `config`. udev assigns group `dxnpu`, mode `0660`. [Upstream recovery attributes](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/blob/v2.7.1/modules/rt/dxrt_drv_recovery.c), [enclosure setup](../thunderbolt-linux/README.md).

In the same device directory, `queue/protocol` reports `V1`, `V2`, or `undecided` before auto selects a protocol. `queue/fw_v1_host` reports `1` when V2-capable firmware has seen a V1 host since boot, `0` before that, or `unknown` when the information is unavailable.

## Module parameters

Under `/sys/module/<module>/parameters/` (module-wide; keep defaults during benchmarks; [patch 0003](../driver/patches/0003-dxm1-dispatch-latency.patch), [patch 0006](../driver/patches/0006-dxm1-v32-sg-opt-in.patch)):

| Module and parameter | Default | Effect |
| --- | --- | --- |
| `dxrt_driver.queue_proto` | `1` | `1` selects V1, `2` forces V2, and `0` selects by firmware capability on the first request or fast mapping attempt. Auto keeps that choice for the whole module load, including recovery and rebinding. An auto-selected V2 request needs firmware that advertises V2. |
| `dxrt_driver.fw_reboot_ready_timeout_ms` | `30000` | Initial mailbox-ready timeout after a firmware reboot |
| `dxrt_driver.late_ready_window_ms` | `120000` | Extra watch after a readiness timeout. Set to `0` to disable. |
| `dxrt_driver.fast_opt` | `0x15f` | Bits 0/1 cut submit/reply MMIO; bit 2 polls coherent DMA; bit 3 overlaps H2D and queue lock; bit 4 polls single-graph reply slot; bit 6 sets high priority; bit 7 enables bound submit; bit 8 defers enqueue ACK wait; bit 9 enables polled SG (`0` = 3.0.0 sequence) |
| `dxrt_driver.fast_bound` | `1` | Bound op when bit 7 is set (needs matching `SCHEDULE`) |
| `dxrt_driver.fast_keepalive_us`, `fast_keepalive_cpu` | `0`, `-1` | Post-call message-RAM poll period/CPU (`0` disables) |
| `dxrt_driver.fast_qos_us` | `-1` | CPU wake-latency constraint while fast window is mapped |
| `dxrt_driver.fast_trace` | `0` | Write phase timestamps at byte 2,048 of results page (header in patch 0003) |
| `dx_dma.fast_sg_max_blocks` | `32` | Max polled SG blocks (clamped to 1,024; `0` disables) |
| `dx_dma.dx_reg_max_pinned_mb` | `1024` | System-wide pinned-memory cap in MiB, plus per-owner and `RLIMIT_MEMLOCK` limits. [Upstream registry](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/blob/v2.7.1/modules/pci_deepx/dx_buf_registry.c#L70). |
| `dxrt_driver.fast_fault`, `dx_dma.fast_dma_fault` | `0` | One-shot fault hooks for test hardware ([testing.md](testing.md)) |
