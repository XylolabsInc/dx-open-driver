<!-- SPDX-License-Identifier: GPL-2.0-only
     Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. -->

# Driver testing

## Patch verification

| Patches | Method and result |
| --- | --- |
| 0001 | Clean apply; normal and `DX_DEBUG_FS` builds on Linux `7.0.0-48-generic`; symbol, shell, and udev checks. Physical hotplug outside scope. |
| 0002 | Direct PCIe DX-M1 (firmware 2.7.6): four module loads passed byte-exact checks across legacy DX-RT, coherent, and 3-channel batched paths (all three channels observed). |
| 0003 | Silicon paired dispatch/decode timing; twenty `SIGKILL` runs, error replies on both reply paths, two abandoned transfers/direction; every next session passed on call 1. |
| 0004 | 3.2.0 builds on Linux `7.0.0-48-generic`; offline UBSan harness (reordering, bad/dup waits, refill, close drain, chains, SG fallback/quarantine) and emulated endpoint (ENOMEM, byte parity). |
| 0005 to 0009 | Clean nine-patch apply on v2.7.0; static review of ABI 3/4 caps, opt-in/bounded SG, error retirement and lock release, reset ordering, failed status reads, ACK cleanup. Live repeat-fault/reclaim open. |
| 0010 | Both modules built with `W=1` and sparse against kernel.org 7.3.10 and 6.12.123. The build on 7.3.10 uses `strscpy` for IRQ names. The stub suite covers the high-queue address, both doorbells, and the recovery cases below. |

Links: [changes-from-upstream.md](changes-from-upstream.md), [3.1.0 patch from the fault test, in v0.1.0](https://github.com/XylolabsInc/dx-open-driver/blob/v0.1.0/driver/patches/0003-dxm1-dispatch-latency.patch).

## Hardware-free driver checks

Run `make test-driver DX_SOURCE=/path/to/dx_rt_npu_linux_driver` with Python 3
and a C compiler. The test stages the full patch series and compiles the driver
functions under test with PCI, DMA, and kernel stubs. The 30 cases cover remove
and DMA drain order, file lifetime, runtime PM, PCI restore, link detection,
BAR mapping, queue addressing, and recovery.

The assertions below failed when the corresponding behavior was disabled.
All 23 source mutations were rejected, including the five from the second review
that passed the previous suite.

| Stub check | Mutation that failed |
| --- | --- |
| 12 | Return `EIO` from a fenced event ioctl, or reject an event at the transport gate. |
| 17 | Skip cleanup in a fenced state, leave the epoch or event queue intact, or skip the PCI IRQ wake when its flag is set. |
| 18 | Give up on a state transition after a failed compare-and-exchange. |
| 19 | Remove detach from the legacy IRQ wait predicate. |
| 20 | Enter a blocking PCI IRQ wait after another reader drains the V2 event queue. |
| 21 | Treat an all-ones queue handshake as a firmware timeout. |
| 22 | Remove `FW_HANG` from the link-down fence. |
| 23 | Hand a fenced manual recovery to the link worker on `EAGAIN`, including when only `PERM_FAIL` is exempted. |
| 24 | Return on mid-recovery detach before finalizing state. |
| 25 | Apply in-place link rules to a fresh binding, or lift `PERM_FAIL` on probe. |
| 26 | Omit the UP recheck after the manual recovery mutex is released. |
| 27 | Wake readers before publishing `WAITING_USER` on a failed reset. |
| 28 | Skip the legacy IRQ wake after a firmware reboot timeout. |
| 29 | Count all ones as a mailbox drop, or skip the initial mailbox readiness check. |
| 30 | Fence on a readiness probe’s transport error, or accept all-ones mailbox flags. |

The stub suite exercises driver state and wait predicates. Hardware checks
still include real firmware and reset timing, eDMA drain on physical removal,
and byte-exact inference after a short link loss or a replug during decoding.

## Dispatch latency

3.1.0 measurements on AMD Ryzen 5 9600X (6C/12T), AMD B850, 64 GB (2x32 GB) DDR5-5200, 2 TB NVMe SSD (PCIe 5.0 x4, 32 GT/s), Ubuntu 26.04.1 LTS (Linux 7.0.0-48-generic), DEEPX DX-M1 (4 GB, PCIe 3.0 x4, 8 GT/s), firmware 2.7.6, byte-identical outputs. Per call: 8 LFM3-1.7B layer graphs, 300 calls each, 100 µs gap, wall minus firmware time, median of 3 alternating rounds. Decode: 128-token prompt, 128 greedy tokens, MTP off, 3 alternating pairs.

| Setting | µs per call | LFM3-1.7B ms/token | Qwen3-0.6B ms/token |
| --- | ---: | ---: | ---: |
| `fast_opt=0` (3.0.0 sequence) | 116.8 | 55.72 | 29.86 |
| default `0x15f` | 71.7 | 52.16 | 25.80 |
| default + `fast_keepalive_us=10 fast_keepalive_cpu=11` | 69.4 | n/a | n/a |

## Reproduce the checks

Build without installing as in the [README](../README.md#quickstart-for-agents). Record kernel release, DKMS version, `--info` firmware, capabilities, and graph files on a reserved, idle DX-M1 ([runtime probe docs](https://github.com/XylolabsInc/dx-open-runtime/blob/main/tools/README.md#dx-m1-dispatch-benchmark)).

| Probe | Pass condition |
| --- | --- |
| `dx_open_rt --info`, `--caps`, `--dma-test` | Expected accelerator, ABI limits, clean DMA round trip |
| `map_probe 20` | Twenty fresh fds map ABI 3 size (`<= 1 MiB`); `ENOMEM` allowed on separate ABI 4 max-size attempt |
| `dispatch_bench --async --batch 5 graph.dxnn` | Output matches sync run byte for byte, including batch refill |
| `dispatch_bench --async --teardown long-graph.dxnn` | Fresh sessions succeed after mapped fd close and `SIGKILL` of active submitter |
| `dispatch_bench --window-4m --async medium.dxnn` | With trace + coherent polling, graph fits mapping and both directions report polled blocks |
| `dispatch_bench --sg --async large.dxnn` | Transfer `> 4 MiB` within SG cap; both directions report polled blocks and match dmaengine (`--huge` if fragmented) |
| `chain_test first.dxnn next.dxnn` | Matches sequential host-mediated calls (compatible layouts + byte counts); rejects invalid chains |
| `chain_test --expect-fault first.dxnn next.dxnn` | Dedicated board with `fast_fault=1`: `EPROTO` then `EIO` on same fd; fresh session succeeds |

Recovery regression: `--recover`, then `--info`, then byte-exact inference. Enclosure check: [hotplug verifier](../thunderbolt-linux/README.md#verify).
