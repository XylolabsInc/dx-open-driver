<!-- SPDX-License-Identifier: GPL-2.0-only -->

# Driver interfaces

The runtime character device is `/dev/dxrtN`. The legacy `DXRT_IOCTL_MESSAGE` (`0x40184400`) carries commands such as `IDENTIFY`, `SCHEDULE`, memory transfers, buffer registration, request submit and response read, and `RECOVERY`. The public DEEPX header and patches define the envelope and command records. The fast ioctls run on the same file descriptor. [Upstream `dxrt_drv.h`](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/blob/v2.7.0/modules/include/dxrt_drv.h) and [patch 0002](../driver/patches/0002-dxm1-exec.patch)

## Execution ABI

The patched `modules/include/dx_fast.h` defines these requests. The three `EXEC_*` calls for a single slot and `EXEC_BATCH` take an integer slot. The capability, plan, and chain calls take pointers to their records. [ABI definitions](../driver/README.md#execution-abi-3) and [extensions](../driver/README.md#execution-abi-4-extensions)

| ioctl | Request | Contract |
| --- | --- | --- |
| `FAST_CAPS` | `0x80184440` | ABI 3. Up to 32 graphs per plan, 1,024 slots, a 1 MiB mapping including results, at most 2,000 µs of spin, and three channels on DX-M1. |
| `FAST_PLAN` | `0x43284441` | Install a plan with graph offsets and extents, I/O selection, and spin budget. |
| `EXEC_SYNC` | `0x4442` | Run a single graph and return results synchronously. |
| `EXEC_BATCH` | `0x4443` | Run independent graphs with one shared input and return results in plan order. |
| `FAST_CAPS_V2` | `0x80184444` | ABI 4 extension. Advertise feature bits, mapping size, SG byte and block caps, and chain length. |
| `EXEC_SUBMIT` | `0x4445` | Finish input DMA and post up to three graphs before returning. |
| `EXEC_WAIT` | `0x4446` | Match the submitted slot, retire replies, refill remaining graphs, finish output DMA, and publish results. |
| `EXEC_CHAIN` | `0x40244447` | Run two to eight single-graph plans in sequence. Each intermediate stays in device memory. |

ABI 3 capability queries always advertise the 1 MiB compatibility limit. ABI 4 is optional, with bits 0, 1 and 2 for async, polled SG, and chains. An `EINVAL`, `ENOTTY`, or `EOPNOTSUPP` extension query means the client should stay on ABI 3. Polling SG is advertised only with bit 9 of `fast_opt` set and a positive effective SG block limit. [Capability implementation](../driver/patches/0009-dxm1-v32-reclaim-hardening.patch) and [ABI 3 cap](../driver/patches/0005-dxm1-v32-abi3-cap-sg-blocks.patch)

The fast code permits one outstanding job per file. It returns `EBUSY` for plan replacement, another execution, or scheduler deletion during that job. A wrong wait slot returns `EINVAL` and leaves the original job pending. Read the 40-byte result records in the first mapped page only after successful completion. Device-wide request IDs and the session's reply matching handle replies arriving out of order. A chain validates every plan before DMA, including the preceding output offset and byte count. Its producer sets `SKIP_OUT`, its consumer sets `SKIP_IN`, and intermediate graphs set both. Match the actual tensor encodings in the caller. [Job and chain code](../driver/patches/0004-dxm1-v32-window-async-pdma.patch) and [adjacency fix](../driver/patches/0007-dxm1-v32-no-lockout.patch)

## Sysfs

The [enclosure verifier](../thunderbolt-linux/verify-thunderbolt-hotplug.sh) reads the driver binding and the PCI device's `resource`, `msi_irqs`, `current_link_speed`, `current_link_width`, `power/control`, `power/runtime_status`, and `d3cold_allowed` under `/sys/bus/pci/devices/<BDF>/`. It waits for `ready` in `/sys/class/dxrt/dxrtN/recovery/link_state` on a replacement binding. The same recovery group exposes read-only `recovery_count`, `recovery_fail_count`, `last_recovery_jiffies`, `last_recovery_reason`, and `config`. The udev helper grants access to the runtime and DMA device nodes through group `dxnpu` with mode `0660`. [Upstream recovery attributes](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/blob/v2.7.0/modules/rt/dxrt_drv_recovery.c#L765) and [enclosure setup](../thunderbolt-linux/README.md)

## Module parameters

The patch series declares these knobs under `/sys/module/<module>/parameters/`. Preserve the original values when benchmarking. Some settings affect every client of the module. [Dispatch patch](../driver/patches/0003-dxm1-dispatch-latency.patch) and [SG defaults](../driver/patches/0006-dxm1-v32-sg-opt-in.patch)

| Module and parameter | Default | Effect |
| --- | --- | --- |
| `dxrt_driver.fast_opt` | `0x15f` | Bits 0 and 1 reduce submit and reply MMIO. Bit 2 polls coherent DMA. Bit 3 overlaps input DMA and queue lock. Bit 4 polls the single-graph reply slot. Bit 6 sets high priority. Bit 7 enables bound submission. Bit 8 defers enqueue ACK wait. Bit 9 enables polled SG. Use `0` for the 3.0.0 dispatch sequence. |
| `dxrt_driver.fast_bound` | `1` | Bound operation when bit 7 is set. Requires a matching schedule. |
| `dxrt_driver.fast_keepalive_us`, `fast_keepalive_cpu` | `0`, `-1` | Period and CPU for a message-RAM read after a fast call. Zero disables it. |
| `dxrt_driver.fast_qos_us` | `-1` | Optional CPU wake latency constraint while the fast window is mapped. |
| `dxrt_driver.fast_trace` | `0` | Write phase timestamps at byte 2,048 of the results page. The trace header added by patch 0003 defines their order. |
| `dx_dma.fast_sg_max_blocks` | `32` | Maximum polled SG block count. The driver clamps it to 1,024. Zero disables this path. |
| `dx_dma.dx_reg_max_pinned_mb` | `1024` | System-wide registered-memory cap in MiB. The registry also checks per-owner count and process memlock. [Upstream registry](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/blob/v2.7.0/modules/pci_deepx/dx_buf_registry.c#L70) |
| `dxrt_driver.fast_fault`, `dx_dma.fast_dma_fault` | `0` | One-shot fault hooks for dedicated test hardware. See [testing](testing.md). |
