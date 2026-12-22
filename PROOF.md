<!-- SPDX-License-Identifier: GPL-2.0-only -->

# Minimal DEEPX v2.7.1 port proof

I ran `git merge-tree --write-tree driver-v323 upstream-v271` in a scratch repository. The two heads shared the DEEPX v2.7.0 parent. Each snapshot covered `modules/`, `release.ver` and `build.ver`.

| Snapshot | Source | Tree |
| --- | --- | --- |
| Base | DEEPX v2.7.0, `8455be625439e005d7b3a375cc79087f4b570404` | `8f240f7d94f1ce2e2e5912563a115aad98473080` |
| Ours | Base plus all ten patches from v0.1.2, `8faba69a4e8f203709389140799e5d56375ee68b` (3.2.3) | `ab28a45b788b6c82c4a047cf66c629f773db8be2` |
| Upstream | DEEPX v2.7.1, `815a0383a823e92592a2c0e5016d954ac59f5627` | `fb185983ea797d4ba13c33f2735a318b37f64f57` |
| Three-way output | Git's tree with five conflicts | `e356f6544ce63a3c79fa39aba03f8d405ed96984` |
| Reference | Conflicts resolved with both sides' changes | `8e72cfc8a7ff1aedc2adf56db684d41d50b7d9af` |
| Minimal port | Upstream plus the ten patches in this branch | `7cf828a237bb9345509c3edcbaf9e8cd1c70b386` |

## Conflict resolutions

| File under `modules/` | Resolution |
| --- | --- |
| `include/dxrt_drv.h` | Use the upstream syscall-note SPDX line alongside the existing Xylolabs notice (A7). |
| `pci_deepx/dx_cdev.c` | Keep the 3.2.3 cdev lifetime code and the v2.7.1 XDMA cleanup, DMA identifiers, and copyright notice (A7). |
| `pci_deepx/dx_cdev_ctrl.c` | Keep the 3.2.3 binding checks and removal of the raw BAR mapping, together with the upstream notice and comment removals (A7). |
| `rt/dxrt_drv_message.c` | Let the upstream V2 enqueue return after unlocking. The 3.2.3 deferred ACK handling runs on the V1 branch. A1 makes both branches use the shared unlock. |
| `rt/dxrt_drv_recovery.c` | Keep the 3.2.3 readiness worker's binding reference and v2.7.1's three late-readiness locals (A7). |

The reference preserves the 3.2.3 `fast_timeout()` byte for byte. Patches 0004–0009 are identical to v0.1.2. A7 comes directly from the inputs. The 30-second firmware reboot wait, late watch after firmware update or CPU reset, awaited RT stable-check and public source headers contribute no new lines to the reference.

## Added and replacement lines

Each numbered entry is an added or replacement line from `git diff --unified=0 --no-indent-heuristic` between the reference and the port. The list includes relocated lines and blank lines from those hunks. Numbers refer to fully patched files.

| Review point | Patch | Change |
| --- | --- | --- |
| A1 | 0002, 0003 | Default to V1, select once per module load, and route V2 under the queue mutex. |
| A2 | 0002 | Reject V2 in fast mmap and ioctl. |
| A3 | 0001 | Hold the live binding during the late watch and use the freezable queue. |
| A4 | 0001 | Hold the live binding for `fw_v1_host`. |
| A5 | 0001 | Disable and drain both delayed works on exit. |
| A6 | 0001 | Exit either explicit reboot wait on a lost binding or epoch change and preserve the new recovery's state. |
| A7 | Upstream and pure ports of 0001–0003 | Keep the upstream reboot wait, late watch, RT stable-check and headers. |
| A8 | 0010 | Declare the two DMAengine exports Linux 7.4 moved to its private header. |

### `modules/include/dxrt_drv.h`

```text
A1  690 u32 dxrt_queue_proto_current(void);
```

### `modules/pci_deepx/include/dmaengine.h`

```text
A8   19 #if LINUX_VERSION_CODE >= KERNEL_VERSION(7, 4, 0)
A8   20 /* Linux 7.4 moved these exported DMAengine declarations to drivers/dma/dmaengine.h. */
A8   21 int dma_async_device_register(struct dma_device *device);
A8   22 void dma_async_device_unregister(struct dma_device *device);
A8   23 #endif
A8   24 [blank]
```

### `modules/rt/dxrt_drv_message.c`

```text
A1  853 static uint dxrt_queue_proto_param = DXRT_QUEUE_PROTO_V1;
A1  856     "Inference queue protocol: 1=V1 (default), 2=V2, 0=auto for this module load");
A1  858 /*
A1  859  * Auto selects once for the module. A rebinding can assign the same card a
A1  860  * different minor, so a per-minor latch would let that card switch protocols.
A1  861  */
A1  862 static u32 dxrt_queue_proto_latch;
A1  863 [blank]
A1  864 u32 dxrt_queue_proto_current(void)
A1  870     return READ_ONCE(dxrt_queue_proto_latch);
A1  871 }
A1  873 static bool dxrt_fw_offers_queue_v2(struct dxdev *dev)
A1  874 {
A1  875     u32 flags;
A1  878         return false;
A1  879     flags = dx_dlmsg_ready_flags(dev->dl);
A1  880     return flags != U32_MAX && (flags & DX_DLMSG_READY_RTOS_BOOTED) &&
A1  881            (flags & DX_DLMSG_READY_QUEUE_V2);
A1  884 static u32 dxrt_queue_proto(struct dxdev *dev)
A1  886     u32 proto = dxrt_queue_proto_current();
A1  887     u32 previous;
A1  889     if (proto)
A1  890         return proto;
A1  891     proto = dxrt_fw_offers_queue_v2(dev) ? DXRT_QUEUE_PROTO_V2 : DXRT_QUEUE_PROTO_V1;
A1  892     previous = cmpxchg(&dxrt_queue_proto_latch, 0, proto);
A1  893     return previous ? previous : proto;
A1  910     proto = dxrt_queue_proto(dev);
A1  912         /* A firmware downgrade or another card may lack V2 in auto mode. */
A1  913         if (READ_ONCE(dxrt_queue_proto_param) != DXRT_QUEUE_PROTO_V2 &&
A1  914             !dxrt_fw_offers_queue_v2(dev)) {
A1  915             ret = -EOPNOTSUPP;
A1  916             goto unlock_queue;
A1  917         }
A1  921         goto unlock_queue;
A1  949 unlock_queue:
A6 2273  * @ctx: File context whose binding is pinned by the ioctl
A6 2274  * @epoch: Recovery epoch reserved by the caller
A6 2300  *        -EAGAIN if the binding or recovery epoch changes during the wait
A6 2306                                         struct dxrt_file_ctx *ctx, int epoch)
A6 2350         if (!dx_pcie_ready(ctx->binding) || atomic_read(&dev->recovery_epoch) != epoch)
A6 2351             return -EAGAIN;
A6 2376         if (!dx_pcie_ready(ctx->binding) || atomic_read(&dev->recovery_epoch) != epoch)
A6 2377             return -EAGAIN;
A6 2473     int i, epoch, num = dev->id;
A6 2526         epoch = atomic_inc_return(&dev->recovery_epoch);
A6 2624             ret = dxrt_wait_fw_reboot_complete(dev, msg, ctx, epoch);
A6 2625             if (ret == -EAGAIN) {
A6 2626                 /* A link event can already own the recovery state. */
A6 2627                 mutex_unlock(&dev->recovery_mutex);
A6 2628                 return ret;
A6 2629             }
```

### `modules/rt/dxrt_drv_recovery.c`

```text
A3  615     struct dw_edma *dw __free(dx_pcie_io) = dx_pcie_io_begin(dev->id, NULL);
A3  619     if (!dw || !dx_pcie_ready(dw))
A3  620         return;
A3  624     dl = dx_pcie_get_dl_area(dev->id);
A3  639             queue_delayed_work(system_freezable_power_efficient_wq,
A3  640                 &dev->late_ready_work, msecs_to_jiffies(dev->late_need_drop ?
A3  662     mod_delayed_work(system_freezable_power_efficient_wq,
A3  663                      &dev->recovery_ready_work, 0);
A3  677     mod_delayed_work(system_freezable_power_efficient_wq, &dev->late_ready_work, 0);
A1  963     proto = dxrt_queue_proto_current();
A4  975     struct dw_edma *dw __free(dx_pcie_io) = NULL;
A4  982     dw = dx_pcie_io_begin(dev->id, NULL);
A4  983     if (!dw || !dx_pcie_ready(dw))
A4  984         return sysfs_emit(buf, "unknown\n");
A4  985     dl = dx_pcie_get_dl_area(dev->id);
A4  986     if (!dx_dlmsg_rtos_up(dl))
A5 1027     /* The workers can queue each other, including while teardown waits. */
A5 1028     disable_delayed_work_sync(&dev->late_ready_work);
A5 1029     disable_delayed_work_sync(&dev->recovery_ready_work);
```

### `modules/rt/dxrt_fast.inc`

```text
A2   59 static int fast_require_v1(struct dxdev *dev)
A2   60 {
A2   61 	if (dxrt_queue_proto(dev) == DXRT_QUEUE_PROTO_V1)
A2   62 		return 0;
A2   63 	pr_warn_ratelimited(MODULE_NAME "%d: fast execution requires queue_proto=1 (V1)\n",
A2   64 			    dev->id);
A2   65 	return -EOPNOTSUPP;
A2   66 }
A2   67 [blank]
A2  345 	ret = fast_require_v1(dx);
A2  346 	if (ret)
A2  347 		return ret;
A2 1244 	if (dxrt_queue_proto_current() == DXRT_QUEUE_PROTO_V2)
A2 1245 		return -EOPNOTSUPP;
```

The deletions in the same diff remove the per-device queue latch and re-probe logic (A1), the unpinned DLMSG helper (A3 and A4), the repeated work cancellation loop (A5), and the unused-context cast in the explicit reboot wait (A6).

## Generated package version

After the patch series, `prepare.sh` writes `v3.3.0` at `release.ver:1` and `modules/pci_deepx/release.ver:1` from `PACKAGE_VERSION="3.3.0"` at `driver/dkms.conf:4`. The staged tree contains `dkms.conf` and omits DEEPX's `build.ver` so the RT module version is exactly 3.3.0. These files account for the packaging differences between the patch tree above and the directory produced by `prepare.sh`.
