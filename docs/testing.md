<!-- SPDX-License-Identifier: GPL-2.0-only
     Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. -->

# Testing

## 3.3.0

Both modules build without compiler warnings from the driver code on Ubuntu `7.0.0-48-generic` (GCC 15.2.0) and on mainline Linux 6.12.0 and 6.17.0 (GCC 14.3.0) and 7.4.0 (GCC 16.0.1 snapshot).

With DKMS 3.2.2 on Ubuntu 26.04.1, these steps left the expected modules in place: install 3.2.3, upgrade to 3.3.0, go back, install 3.3.0 again, uninstall. `modprobe` and `rmmod` were stubs in that run.

3.3.0 has not run on a card yet.

Secure Boot is off on our PCs with a DX-M1, so nobody has enrolled a key or loaded the modules with it on. The commands in the [README](../README.md#secure-boot) that create the key ran in containers of Ubuntu 24.04 and 26.04 and Debian 12 and 13.

## Earlier versions

On a DX-M1 with firmware 2.8.1 and Linux `7.0.0-48-generic`, 3.2.3 gave byte-identical output of a known graph after two module loads and after one `--recover`. `--dma-test` was bit-exact, and Qwen3-1.7B gave the same tokens as 3.2.2 in 5 runs each. `strscpy` runs only if the card gets a single interrupt vector, which our PC doesn't do.

With 3.1.0 we killed twenty clients, forced error replies and abandoned transfers; the next session worked every time. The fault handling of polled SG and of chains has only run without a card. Freeing held memory after repeated faults has been reviewed but not run.

Time per token with the fast path of 3.1.0, 128-token prompt, 128 greedy tokens, AMD Ryzen 5 9600X, firmware 2.7.6:

| Setting | LFM3-1.7B | Qwen3-0.6B |
| --- | ---: | ---: |
| `fast_opt=0` | 55.72 ms | 29.86 ms |
| default | 52.16 ms | 25.80 ms |

## Reproduce the checks

`make test` and `make test-driver` need no card. The probes below need an idle DX-M1 and the [runtime's tools](https://github.com/XylolabsInc/dx-open-runtime/blob/main/tools/README.md).

| Probe | Pass |
| --- | --- |
| `dx_open_rt --info`, `--caps`, `--dma-test` | Card and limits as expected, transfer without errors |
| `map_probe 20` | Twenty mappings of the ABI 3 size; `ENOMEM` is allowed for the ABI 4 size |
| `dispatch_bench --async --batch 5 graph.dxnn` | Output equals the synchronous run |
| `dispatch_bench --async --teardown long-graph.dxnn` | New sessions work after a closed file and a killed client |
| `dispatch_bench --window-4m --async medium.dxnn` | Both directions report polled blocks |
| `dispatch_bench --sg --async large.dxnn` | The same for a transfer above 4 MiB (`--huge` if memory is fragmented) |
| `chain_test first.dxnn next.dxnn` | Output equals separate calls; invalid chains are refused |
| `chain_test --expect-fault first.dxnn next.dxnn` | With `fast_fault=1`: `EPROTO`, then `EIO` on the same file; a new session works |

After a change to recovery: `--recover`, `--info`, then a graph with known output. Enclosures: [hotplug check](../thunderbolt-linux/README.md#verify).
