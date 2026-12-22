<!-- SPDX-License-Identifier: GPL-2.0-only
     Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. -->

# Driver testing

## Patch verification

For 3.3.0, `make test-driver` exercises the regular enqueue and fast mmap admission checks with stub firmware that advertises V2. It checks the default V1 handshake, rejection of fast mmap when V2 is selected, and an auto-selected V2 latch across recovery.

The card results below are from earlier driver releases.

| Patches | Method and result |
| --- | --- |
| 0001 | Clean apply; normal and `DX_DEBUG_FS` builds on Linux `7.0.0-48-generic`; symbol, shell, and udev checks. Physical hotplug outside scope. |
| 0002 | Direct PCIe DX-M1 (firmware 2.7.6): four module loads passed byte-exact checks across legacy DX-RT, coherent, and 3-channel batched paths (all three channels observed). |
| 0003 | Silicon paired dispatch/decode timing; twenty `SIGKILL` runs, error replies on both reply paths, two abandoned transfers/direction; every next session passed on call 1. |
| 0004 | 3.2.0 builds on Linux `7.0.0-48-generic`; offline UBSan harness (reordering, bad/dup waits, refill, close drain, chains, SG fallback/quarantine) and emulated endpoint (ENOMEM, byte parity). |
| 0005 to 0009 | Clean nine-patch apply on v2.7.0; static review of ABI 3/4 caps, opt-in/bounded SG, error retirement and lock release, reset ordering, failed status reads, ACK cleanup. Live repeat-fault/reclaim open. |
| 0010 | DX-M1 with firmware 2.8.1 on Linux `7.0.0-48-generic`, 8 MSI vectors: known-good graph byte-exact after two module loads and after one `--recover`; `--dma-test` bit-exact; Qwen3-1.7B, 128-token prompt and 64 tokens, same tokens as 3.2.2 in 5 runs each. `strscpy` runs only with a single MSI vector, so the card test did not reach it. `make test-driver` checks the queue address, both doorbells and that no `strncpy` call is left. |

Links: [changes-from-upstream.md](changes-from-upstream.md), [3.1.0 patch from the fault test, in v0.1.0](https://github.com/XylolabsInc/dx-open-driver/blob/v0.1.0/driver/patches/0003-dxm1-dispatch-latency.patch).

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
