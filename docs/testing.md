<!-- SPDX-License-Identifier: GPL-2.0-only -->

# Driver testing

## Patch verification

| Patches | Method and result |
| --- | --- |
| 0001 | Clean apply; normal and `DX_DEBUG_FS` builds on Linux `7.0.0-48-generic`; symbol, shell, and udev checks. Physical hotplug outside scope. |
| 0002 | Direct PCIe DX-M1 (firmware 2.7.6): four module loads passed byte-exact checks across legacy DX-RT, coherent, and 3-channel batched paths (all three channels observed). |
| 0003 | Silicon paired dispatch/decode timing; twenty `SIGKILL` runs, error replies on both reply paths, two abandoned transfers/direction; every next session passed on call 1. |
| 0004 | 3.2.0 builds on Linux `7.0.0-48-generic`; offline UBSan harness (reordering, bad/dup waits, refill, close drain, chains, SG fallback/quarantine) and emulated endpoint (ENOMEM, byte parity). |
| 0005 to 0009 | Clean nine-patch apply on v2.7.0; static review of ABI 3/4 caps, opt-in/bounded SG, error retirement and lock release, reset ordering, failed status reads, ACK cleanup. Live repeat-fault/reclaim open. |

Links: [changes-from-upstream.md](changes-from-upstream.md), [3.1.0 fault-test commit](https://github.com/XylolabsInc/dx-open-driver/commit/1a56eaa), [dispatch latency](../driver/README.md#dispatch-latency).

## Reproduce the checks

Build without installing via [driver/README.md](../driver/README.md#build-without-installing). Record kernel release, DKMS version, `--info` firmware, capabilities, and graph files on a reserved, idle DX-M1 ([runtime probe docs](https://github.com/XylolabsInc/dx-open-runtime/blob/main/tools/README.md#dx-m1-dispatch-benchmark)).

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
