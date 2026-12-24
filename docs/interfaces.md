<!-- SPDX-License-Identifier: GPL-2.0-only
     Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. -->

# Driver interfaces

`/dev/dxrtN` takes DEEPX's message ioctl `DXRT_IOCTL_MESSAGE` (`0x40184400`), unchanged, and the fast ioctls below.

## Execution ABI

Defined in [`dx_fast.h`](../driver/modules/include/dx_fast.h). `EXEC_SYNC`, `EXEC_BATCH`, `EXEC_SUBMIT` and `EXEC_WAIT` take a slot number, the others a struct pointer.

| ioctl | Request | What it does |
| --- | --- | --- |
| `FAST_CAPS` | `0x80184440` | ABI 3 limits: 32 graphs per plan, 1,024 slots, 1 MiB mapping with results, 2,000 µs spin, 3 channels |
| `FAST_PLAN` | `0x43284441` | Install a plan: offsets, sizes, inputs and outputs, spin time |
| `EXEC_SYNC` | `0x4442` | Run one graph |
| `EXEC_BATCH` | `0x4443` | Run independent graphs with one shared input; results in plan order |
| `FAST_CAPS_V2` | `0x80184444` | ABI 4 features and limits: mapping size, SG bytes and blocks, chain length |
| `EXEC_SUBMIT` | `0x4445` | Copy the input, post up to 3 graphs, return |
| `EXEC_WAIT` | `0x4446` | Wait for the submitted slot, copy the output, publish results |
| `EXEC_CHAIN` | `0x40244447` | Run 2 to 8 single-graph plans in a row, with intermediate data on the card |

- Use ABI 4 only if `FAST_CAPS_V2` succeeds; on `EINVAL`, `ENOTTY` or `EOPNOTSUPP` stay on ABI 3. Feature bits 0, 1 and 2 stand for async, polled SG and chains. Bit 1 needs `fast_opt` bit 9 and an SG block limit above 0.
- One job per open file. While it runs, a plan update, another run or a scheduler delete returns `EBUSY`. `EXEC_WAIT` with the wrong slot returns `EINVAL` and leaves the job alone.
- Results are 40-byte records in page 0 of the mapping. Read them only after completion.
- In a chain, the producer sets `SKIP_OUT`, the consumer `SKIP_IN` and steps in between both. Offset, byte count and tensor layout of each link must match.

## Sysfs

`/sys/class/dxrt/dxrtN/recovery/` has `link_state`, `recovery_count`, `recovery_fail_count`, `last_recovery_jiffies`, `last_recovery_reason` and `config`, all read-only.

## Module parameters

`queue_proto` selects DEEPX's request queue protocol: `1` (default) the old one, `2` the new one, `0` by firmware capability on the first request. The automatic choice holds for all cards until the module is unloaded; `queue/protocol` in the device directory shows it. The fast ioctls and the fast mapping return `EOPNOTSUPP` with the new protocol. After reloading with another `queue_proto`, run `--recover` before sending requests.

Under `/sys/module/<module>/parameters/`:

| Parameter | Default | Effect |
| --- | --- | --- |
| `dxrt_driver.fw_reboot_ready_timeout_ms` | `30000` | Wait for the firmware after `--recover`, a firmware update or a CPU reset |
| `dxrt_driver.late_ready_window_ms` | `120000` | How long to go on watching after a firmware update or CPU reset ran into that timeout (`0` disables). `--recover` has no such watch: run it again |
| `dxrt_driver.queue_proto` | `1` | Request queue protocol, see above |
| `dxrt_driver.fast_opt` | `0x15f` | Fast-path switches. Bits 0 and 1: fewer register reads; 2: poll coherent DMA; 3: overlap input copy and queue lock; 4: poll the reply of a single graph; 6: high priority; 7: bound submit; 8: defer the enqueue acknowledgment; 9: polled SG |
| `dxrt_driver.fast_bound` | `1` | Bound operation when bit 7 is set (needs a matching `SCHEDULE`) |
| `dxrt_driver.fast_keepalive_us`, `fast_keepalive_cpu` | `0`, `-1` | Poll period and CPU after a call (`0` disables) |
| `dxrt_driver.fast_qos_us` | `-1` | CPU wake-up latency limit while the fast window is mapped |
| `dxrt_driver.fast_trace` | `0` | Write timestamps into the results page, layout in [`dx_fast_trace.h`](../driver/modules/include/dx_fast_trace.h) |
| `dx_dma.fast_sg_max_blocks` | `32` | Largest polled SG transfer in blocks (up to 1,024; `0` disables) |
| `dx_dma.dx_reg_max_pinned_mb` | `1024` | Pinned memory of all clients in MiB; `RLIMIT_MEMLOCK` applies as well |
| `dxrt_driver.fast_fault`, `dx_dma.fast_dma_fault` | `0` | Provoke one fault, for tests |
