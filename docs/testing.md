<!-- SPDX-License-Identifier: GPL-2.0-only -->

# Driver testing

## Patch verification

| Patches | Method and result |
| --- | --- |
| 0001 | The Thunderbolt test record has clean application and normal and `DX_DEBUG_FS` builds against Linux `7.0.0-48-generic`, with module symbol checks. It also records shell and udev checks. Physical hotplug was outside that test. |
| 0002 | With a direct PCIe DX-M1 and firmware 2.7.6, four loads of the patched modules passed inference against byte-for-byte references. The tests exercised legacy DX-RT and the new coherent and batched paths in separate sessions. The head test matched every output against the serial result and observed replies on all three channels. |
| 0003 | Paired graph and decode timing measured the dispatch savings on silicon. The driver history also records twenty `SIGKILL` runs, error replies on both reply paths and two abandoned transfers in each direction. Each following session passed on its first call. |
| 0004 | The 3.2.0 series built both modules under Linux `7.0.0-48-generic` headers. Extracted driver logic with UBSan exercised reordering, wrong and duplicate waits, refill, close drain, chain validation and SG fallback and quarantine. An emulated endpoint exercised allocation failure and byte comparison. These were compile and offline checks for the async and SG additions. |
| 0005 to 0009 | Static review traced ABI 3 and ABI 4 capability values, the opt-in and bounded SG path, error retirement and lock release, reset ordering, failed status reads and ACK cleanup. It applied the final nine-patch series to clean upstream v2.7.0. Per-fix live fault and reclaim results are still open. |

See [patch rationale and timing](changes-from-upstream.md), the [3.1.0 fault-test commit](https://github.com/XylolabsInc/dx-open-driver/commit/1a56eaa), and [dispatch conditions](../driver/README.md#dispatch-latency).

## Reproduce the checks

Use the [driver build instructions](../driver/README.md#build-without-installing) to validate patch application and compile without changing the running driver. Record the kernel release, DKMS package, firmware from `--info`, capability values, and the graph files for every hardware test. Run driver probes on a reserved, idle DX-M1. Keep an unmodified reference output for each graph and rerun a known-good graph after changing modules or after failure recovery. [Runtime probe commands and inputs](https://github.com/XylolabsInc/dx-open-runtime/blob/main/tools/README.md#dx-m1-dispatch-benchmark)

| Probe | Pass condition from the probe code |
| --- | --- |
| `dx_open_rt --info`, `--caps`, `--dma-test` | Identify the expected accelerator, read the ABI limits and complete the DMA round trip. |
| `map_probe 20` | Twenty fresh files map the advertised ABI 3 size at or below 1 MiB. `ENOMEM` is an allowed result of the separate ABI 4 maximum-size attempt. |
| `dispatch_bench --async --batch 5 graph.dxnn` | Match every output byte against the synchronous run, including after the wait path refills. |
| `dispatch_bench --async --teardown long-graph.dxnn` | Fresh sessions succeed after closing a file with a live mapping and after killing a child that submitted work. |
| `dispatch_bench --window-4m --async medium.dxnn` | With tracing and coherent polling enabled, the graph fits the mapping and both directions report polled blocks. |
| `dispatch_bench --sg --async large.dxnn` | With tracing and SG polling enabled, both directions report polled blocks. Choose a transfer over 4 MiB within the SG limit and compare with the registered dmaengine reference. Use `--huge` when fragmented pages exceed the block cap. |
| `chain_test first.dxnn next.dxnn` | Match a chain to sequential host-mediated calls and reject invalid plan sequences at the ABI level. Supply compatible tensor layouts as well as byte counts. |
| `chain_test --expect-fault first.dxnn next.dxnn` | On a dedicated device with `fast_fault=1` armed, observe `EPROTO` followed by `EIO` on the same file. Run a fresh session afterwards to check device availability. |

For a recovery regression, run `--recover` followed by `--info` and compare one inference byte for byte. For the enclosure path, the [hotplug verifier](../thunderbolt-linux/README.md#verify) checks power settings, presence of BAR and MSI resources, and `ready` after an idle reconnect.
