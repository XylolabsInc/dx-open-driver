<!-- SPDX-License-Identifier: GPL-2.0-only
     Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. -->

# DX-M1 Linux driver (`dxm1-open 3.2.2`)

DKMS patchset for `dx_dma` and `dxrt_driver` on [DEEPX-AI/dx_rt_npu_linux_driver v2.7.0](https://github.com/DEEPX-AI/dx_rt_npu_linux_driver/tree/v2.7.0). Keeps `DXRT_IOCTL_MESSAGE` (`0x40184400`) compatible with `libdxrt.so`. Patch series ([changes-from-upstream.md](../docs/changes-from-upstream.md)):

- `0001`: [Thunderbolt/USB4 PCIe lifetime and link recovery](patches/0001-dxm1-thunderbolt-usb4-resilience.patch)
- `0002`: Shared DMA mappings, `EXEC_SYNC`, 3-core `EXEC_BATCH`
- `0003`: [Polled DMA, fewer message-RAM reads, response-slot polling](patches/0003-dxm1-dispatch-latency.patch) ([Dispatch latency](#dispatch-latency))
- `0004` to `0009`: [4 MiB window, polled SG, async execution](patches/0004-dxm1-v32-window-async-pdma.patch), [ABI 3 mapping cap](patches/0005-dxm1-v32-abi3-cap-sg-blocks.patch), [opt-in polled SG](patches/0006-dxm1-v32-sg-opt-in.patch), [no device fence on late/mismatched replies](patches/0007-dxm1-v32-no-lockout.patch), [abandoned DMA reclaim](patches/0008-dxm1-v32-free-held-dma.patch), [reclaim hardening](patches/0009-dxm1-v32-reclaim-hardening.patch)

## Install (DKMS)

Requires kernel headers, `dkms`, `git`, `make`, and an upstream v2.7.0 tree with `modules/` and `release.ver` (`DX_SOURCE`, defaults to `/usr/src/dxrt-driver-dkms-2.7.0-2` on upgrade). Stop DX-M1 clients first.

```sh
sudo env DX_SOURCE=/path/to/dx_rt_npu_linux_driver bash driver/install.sh
```

Stages `/usr/src/dxm1-open-3.2.2`, removes prior `dxrt-driver-dkms` or `dxm1-open` DKMS entries, installs (`AUTOINSTALL="yes"`), and loads `dxrt_driver`. Device nodes use mode `0660`; grant access via udev (e.g. `SUBSYSTEM=="dxrt", GROUP="dxnpu", MODE="0660"`).

Check version and capabilities (`dx_open_rt` from [dx-open-runtime](https://github.com/XylolabsInc/dx-open-runtime)):

```sh
dkms status -m dxm1-open
dx_open_rt --info
dx_open_rt --caps
```

Uninstall (stop clients first):

```sh
sudo rmmod dxrt_driver dx_dma
sudo dkms remove -m dxm1-open -v 3.2.2 --all
sudo rm -rf /usr/src/dxm1-open-3.2.2 && sudo depmod -a
```

## Build without installing

```sh
out=$(mktemp -d /tmp/dxm1-build.XXXXXXXX)
DX_SOURCE=/path/to/dx_rt_npu_linux_driver bash driver/build.sh "$out"
```

## Execution ABI 3

Structs are defined in patched `modules/include/dx_fast.h` (mirrored in [dx-open-runtime](https://github.com/XylolabsInc/dx-open-runtime)).

| ioctl | Number | Purpose |
| --- | --- | --- |
| `FAST_CAPS` | `0x80184440` | Query ABI version (`3`), max ops (`32`), plan slots (`1024`), mapping limit (`1 MiB`, results page included), max spin (`2000 µs`), channels (`3`) |
| `FAST_PLAN` | `0x43284441` | Register a single-graph or batch execution plan in slot `0..1023` |
| `EXEC_SYNC` | `0x4442` | Execute one planned graph synchronously over mapped or pinned DMA |
| `EXEC_BATCH` | `0x4443` | Dispatch `2..32` independent graphs sharing one input, up to 3 in flight across the 3 firmware response channels (firmware assigns each response channel; channel-to-core mapping is unknown) |

## Execution ABI 4 extensions

`FAST_CAPS` keeps version 3, its 24-byte layout, and 1 MiB `max_mapping` so existing ABI 3 clients mapping `caps.max_mapping` directly do not fail without free order-10 pages. `FAST_CAPS_V2` reports version 4, feature bits, and a 4 MiB limit; allocations above 1 MiB fail fast without reclaim or compaction so callers can retry smaller mappings on `ENOMEM`. On `EINVAL`, `ENOTTY`, or `EOPNOTSUPP`, use ABI 3.

| ioctl | Number | Argument and effect |
| --- | --- | --- |
| `FAST_CAPS_V2` | `0x80184444` | Pointer to 6 u32s: version, features, mapping bytes, SG bytes, SG blocks (`fast_sg_max_blocks`, max 1024), chain length |
| `EXEC_SUBMIT` | `0x4445` | Integer slot: finish H2D, post up to 3 requests, return |
| `EXEC_WAIT` | `0x4446` | Same slot: reap replies, refill larger batches, finish D2H, publish results in plan order |
| `EXEC_CHAIN` | `0x40244447` | Pointer to count + 8 u32 slots: run 2 to 8 single-graph plans synchronously |

Feature bits: bit 0 = async execution, bit 1 = polled SG (set only when `fast_opt` bit 9 is set and `fast_sg_max_blocks != 0`), bit 2 = chaining.

- One outstanding plan per open file; a second submit, plan update, chain, sync run, or scheduler delete returns `EBUSY`. A wrong wait slot returns `EINVAL` without disturbing the active job. Wait before reading output or reusing the arena; closing drains accepted requests without starting further graphs or copying outputs.
- A reply with an error status or unexpected channel retires its request and ends that session (`EIO` on later calls; reopen) without fencing other clients. Late ISR copies of slot-polled replies drop.
- A 3 s reply timeout, queue-lock timeout, or enqueue-ACK timeout fences the device (`EIO` for all clients). Stop all clients and run `dx_open_rt --recover` (`DXRT_CMD_RECOVERY`) to reset DMA channels and reboot firmware. Do not reload `dxrt_driver` instead (skips both steps and leaks abandoned `dx_dma` memory).
- Chains set `SKIP_OUT` on producers, `SKIP_IN` on consumers, both on interior plans, and require matching offset, byte count, and tensor layout. The driver checks the whole chain before H2D, waits for each producer, and writes one result per plan.

### DMA storage

Map a shared read/write window at offset 0 (page-rounded allocation; page 0 holds results). Coherent plans need room for input plus output span including batch gaps. Larger graphs can register two exact-length user buffers before `mmap` (with a results-only mapping if all graphs are pinned); pinned buffers count against `dx_reg_max_pinned_mb` and `RLIMIT_MEMLOCK` (`ulimit -l`).

Polled SG for registered buffers is off by default (`fast_opt` bit 9; registered buffers otherwise use dmaengine as in 3.1.0). When enabled, it handles up to 32 MiB/direction and up to `fast_sg_max_blocks` blocks of at most 1 MiB each (default 32, max 1024 via `/sys/module/dx_dma/parameters/fast_sg_max_blocks`) on eDMA channel 0 under dmaengine run/ownership locks. Contiguous segments coalesce and split at 1 MiB; busy channels or lists over `fast_sg_max_blocks` fall back to dmaengine before the first doorbell. Partial transfers fail without replay. Trace words 37 and 38 report H2D and D2H polled block counts (`0` = skipped or dmaengine).

If a polled block cannot be stopped, its window or registered buffer stays allocated/pinned (and charged against `dx_reg_max_pinned_mb` and `RLIMIT_MEMLOCK`) until a later DMA channel reset confirms every channel idle (all-ones status never counts as idle) or resets the endpoint (`dx_open_rt --recover`), or until device removal. A transfer cut short by a reset is freed by the next reset.

## Dispatch latency

Writable `dxrt_driver` parameters under `/sys/module/dxrt_driver/parameters/`:

| Parameter | Default | Effect |
| --- | --- | --- |
| `fast_opt` | `0x15f` | Bit mask below (`0` restores 3.0.0 sequence) |
| `fast_keepalive_us`, `fast_keepalive_cpu` | `0`, `-1` | Read one message-RAM word every N µs on that CPU for 20 ms after each call |
| `fast_qos_us` | `-1` | CPU wakeup-latency limit while a fast window is mapped |
| `fast_trace` | `0` | Copy per-call phase stamps to byte 2048 of results page (`modules/include/dx_fast_trace.h`) |
| `fast_bound` | `1` | `npu_bound_op` for bit 7 |
| `fast_fault`, `dx_dma fast_dma_fault` | `0` | One-shot test fault: fail next reply / abandon next polled H2D (`1`) or D2H (`2`) block |

| Bit | Name | Change |
| --- | --- | --- |
| 0 | submit | Read queue geometry and enable flag once per `SCHEDULE`; read indices with one 64-bit read; poll MMIO without `udelay(1)` |
| 1 | resp | Reply ISR reads 32 bytes via four 64-bit reads (bandwidth words left 0) |
| 2 | pdma | Program eDMA channel 0 directly for mapped window without IRQ and poll status under dmaengine locks; stop failed block (STOP doorbell, soft or engine reset) before release |
| 3 | overlap | Run H2D copy during queue-lock handshake; write request after copy finishes |
| 4 | rpoll | Single-graph `EXEC_SYNC`/`EXEC_WAIT` polls reply (id, time, status, `proc_id`) from response slot; mismatch disables slot reads for session |
| 6 | prio | Set `prior = N_PRIORITY_HIGH` |
| 7 | bound | Set `bound = fast_bound` (requires matching `SCHEDULE`); off by default |
| 8 | noack | Defer enqueue ACK wait to next queue lock (fast or legacy) or close |
| 9 | psg | Polled SG for registered buffers (block by block); off by default |

64-bit message-RAM reads enable only after matching two 32-bit reads per session. New plans drain stale replies; `EXEC_WAIT` preserves early replies; unknown IDs drop. Firmware 2.7.6 requires the queue-lock handshake for enqueue ACKs. `req_id` increments monotonically per device across sessions (no longer resets to 1 per open file).

3.1.0 measurements on AMD Ryzen 5 9600X (6C/12T), AMD B850, 64 GB (2x32 GB) DDR5-5200, 2 TB NVMe SSD (PCIe 5.0 x4, 32 GT/s), Ubuntu 26.04.1 LTS (Linux 7.0.0-48-generic), DEEPX DX-M1 (4 GB, PCIe 3.0 x4, 8 GT/s), firmware 2.7.6, byte-identical outputs. Per call: 8 LFM3-1.7B layer graphs, 300 calls each, 100 µs gap, wall minus firmware time, median of 3 alternating rounds. Decode: 128-token prompt, 128 greedy tokens, MTP off, 3 alternating pairs.

| Setting | µs per call | LFM3-1.7B ms/token | Qwen3-0.6B ms/token |
| --- | ---: | ---: | ---: |
| `fast_opt=0` (3.0.0 sequence) | 116.8 | 55.72 | 29.86 |
| default `0x15f` | 71.7 | 52.16 | 25.80 |
| default + `fast_keepalive_us=10 fast_keepalive_cpu=11` | 69.4 | n/a | n/a |

~36 µs per call is firmware time between queue release doorbell and reply outside `inf_time`, independent of graph size or host settings.

License: [LICENSE](../LICENSE) (GPL-2.0-only), [NOTICE](../NOTICE).
