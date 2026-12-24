<!-- SPDX-License-Identifier: GPL-2.0-only
     Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. -->

# DMA and memory

Offsets in a plan are relative to the DRAM base from `IDENTIFY`. Call `IDENTIFY` first. The window needs the card for itself: `mmap` returns `EBUSY` while another file has the device open, and other programs can't open it until the file is closed. `mmap` at file offset 0 allocates the DMA window; page 0 holds results and trace records. A host address of 0 selects the window after page 0, any other address must be a registered buffer of the same file and the same length.

## Choosing storage

| Storage | Use and limits |
| --- | --- |
| Coherent window | Shared, read/write `mmap`. Size it for results, input and returned output. 1 MiB with ABI 3, up to 4 MiB with ABI 4. On `ENOMEM` use a smaller window or registered buffers |
| Registered user buffers | Register before `mmap`. Pinned for one direction; owner and length must match. A window for results alone is enough if all plans use them. Counts against `RLIMIT_MEMLOCK` |
| Unregistered buffers | Only with `DXRT_IOCTL_MESSAGE`, mapped for each transfer |

In a batch the input is copied once. Reserve the full output area of every graph on the card, also if the host reads less.

## Transfer modes

Transfers from the window are polled on DMA channel 0; registered buffers go through the kernel's dmaengine. `fast_opt` bit 9 polls registered buffers too, in blocks of up to 1 MiB and up to 32 MiB per direction. If a channel is busy or there are too many blocks, the driver uses dmaengine instead.

If a transfer can't be stopped, its memory stays pinned after the file is closed until the engine is safe ([held memory](recovery-and-reset.md#held-memory)).
