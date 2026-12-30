# SPDX-License-Identifier: GPL-2.0-only
# Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc.

"""Run staged driver functions against userspace implementations of kernel APIs."""

import os
from pathlib import Path
import re
import shlex
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parent.parent


def functions(path, *names):
    source = path.read_text()
    for name in names:
        match = re.search(
            rf"^[\w *]+\b{name}\([^;{{}}]*\)\n\{{\n.*?^\}}$",
            source,
            re.MULTILINE | re.DOTALL,
        )
        if not match:
            raise ValueError(f"{path}: cannot find definition of {name}")
        line = source.count("\n", 0, match.start()) + 1
        yield f'#line {line} "{path.name}"\n{match[0]}'


def section(text, start, end):
    start_at = text.index(start)
    return text[start_at:text.index(end, start_at)]


def driver_code(modules):
    pcie = modules / "pci_deepx"
    rt = modules / "rt"
    probe = next(functions(pcie / "dw-edma-pcie.c", "dx_dma_pcie_probe"))
    message = (pcie / "dx_message.c").read_text()

    yield section(message, "#define MSGRAM_MSG_OFFSET_V3", "typedef enum dxresp_lock_t")
    yield section(message, "#define EP_IRQ_NORMAL_QUE0_LOCK_OFFSET", "/* Fast callers")
    yield from functions(pcie / "dx_util.c", "dx_dev_free", "dx_pcie_get", "dx_pcie_put",
                         "dx_pcie_detached", "dx_pcie_ready", "dx_dev_publish",
                         "dx_pcie_io_end", "dx_dev_unpublish", "dx_pcie_io_begin")
    yield from functions(pcie / "dw-edma-pcie.c", "dx_dma_release_binding")
    # These probe blocks depend only on PCI BAR and devres APIs.
    yield """
static int probe_binding(struct pci_dev *pdev, struct dw_edma **out)
{
    struct device *dev = &pdev->dev;
    struct dw_edma_chip *chip = pci_get_drvdata(pdev);
    struct dw_edma *dw;
    int err;
""" + section(probe, "\tif (!chip)", "\terr = pci_disable_link_state") + """
    *out = dw;
    return 0;
}
"""
    yield """
static int probe_bars(struct pci_dev *pdev, struct dw_edma_pcie_data vsec_data,
                      void **bars)
{
    struct device *dev = &pdev->dev;
    int i, mask;
""" + section(probe, "\tif (vsec_data.rg.bar", "\n\tpci_set_master(pdev);") + """
    return 0;
}
"""
    yield from functions(pcie / "dx_link_health.c", "dx_pcie_check_link_health",
                         "dx_pcie_mmio_safe", "dx_dma_quiesce_for_link_down",
                         "dx_link_health_start", "dx_link_health_stop")
    yield """
static void probe_publish(struct dw_edma *dw)
{
""" + section(probe, "\tatomic_set(&dw->dev_state, DX_DEV_LIVE);",
              '\n\tpci_info(pdev, "[%s] Probe Done!!') + "}\n"
    yield from functions(pcie / "dw-edma-v0-core.c", "dx_restore_pci_state")
    yield from functions(pcie / "dw-edma-pcie.c", "dx_dma_quiesce_channels",
                         "dx_dma_quiesce", "dx_dma_pcie_remove")
    yield from functions(pcie / "dw-edma-thread.c", "dw_edma_wait_done")
    yield from functions(pcie / "dx_sgdma.c", "dx_sgdma_ready_for_channel_alloc")
    yield from functions(pcie / "dx_message.c", "dx_pcie_set_message_ram_offs",
                         "dx_pcie_get_request_queue", "dx_notify_addr", "dx_fast_notify",
                         "dx_pcie_clear_event_response")
    yield section(message, "#define EP_IRQ_MSG_OFFSET", "static uint32_t dx_pcie_is_notify_enable")
    yield from functions(pcie / "dx_message.c", "dx_pcie_is_notify_enable",
                         "dx_pcie_notify_msg_to_device", "dx_pcie_try_notify_msg_to_device")
    yield from functions(rt / "dxrt_drv_cdev.c", "dxrt_dev_open")

    rt_message = rt / "dxrt_drv_message.c"
    recovery = rt / "dxrt_drv_recovery.c"
    fast = rt / "dxrt_fast.inc"
    yield from functions(rt_message, "dxrt_range_ok")
    yield from functions(pcie / "dx_sgdma.c", "dx_sgdma_len_ok")
    yield next(line for line in rt_message.read_text().splitlines()
               if line.startswith("#define DXRT_MSG_DATA_SIZE"))
    yield section(rt_message.read_text(), "enum {\n    DXRT_QUEUE_PROTO_V1",
                  "u32 dxrt_queue_proto_current")
    yield from functions(rt_message, "dxrt_queue_proto_current", "dxrt_fw_offers_queue_v2",
                         "dxrt_queue_proto", "dxrt_npu_run_requset_acc")
    yield from functions(fast, "fast_require_v1", "dxrt_fast_ioctl")
    # Keep the mmap admission checks and omit VM/DMA allocation.
    mmap = next(functions(fast, "dxrt_fast_mmap"))
    yield section(mmap, "#line", "\t/* mmap holds") + "\t(void)s;\n\t(void)cpu;\n\treturn 0;\n}\n"

    yield from functions(rt_message, "dxrt_msg_to_dev", "dxrt_recovery_send_msg")
    yield section(recovery.read_text(), "static atomic_t dxrt_ping_seq_gen",
                  "static int fw_ping_probe")
    yield section(recovery.read_text(), "#define DXRT_LATE_READY_POLL_MS", "/*")
    yield from functions(recovery, "reason_str", "perm_fail_check",
                         "dxrt_wait_fw_reboot_mailbox_cycle",
                         "dxrt_wait_fw_reboot_legacy_settle", "fw_ping_probe",
                         "fw_send_stable_check", "dxrt_late_ready_work_fn",
                         "dxrt_watch_late_ready", "dxrt_recovery_state_deinit",
                         "dxrt_link_event_notify", "dxrt_forget_fast_acks",
                         "dxrt_recovery_ready_work_fn")
    yield section(rt_message.read_text(), "#define DXRT_FW_CMD_ACK_WINDOW_MS",
                  "static int dxrt_wait_fw_reboot_complete")
    yield from functions(rt_message, "dxrt_wait_fw_reboot_complete", "dxrt_recovery_device")


def check_removed_kernel_calls(modules):
    """Linux 7.2 removed strncpy, so a module that calls it does not build there."""
    for path in sorted([*modules.rglob("*.[ch]"), *modules.rglob("*.inc")]):
        for number, line in enumerate(path.read_text(errors="replace").splitlines(), 1):
            if re.search(r"\bstrncpy\s*\(", line):
                raise ValueError(f"{path.relative_to(modules)}:{number}: strncpy does not exist since Linux 7.2")


def main():
    with tempfile.TemporaryDirectory(prefix="dx-driver-regressions-") as tmp:
        out = Path(tmp)
        staged = out / "staged"
        subprocess.run(["bash", ROOT / "driver/prepare.sh", staged], check=True)
        check_removed_kernel_calls(staged / "modules")
        (out / "driver-under-test.h").write_text("\n\n".join(driver_code(staged / "modules")))
        executable = out / "driver-regressions"
        compiler = shlex.split(os.environ.get("CC") or "cc")
        subprocess.run([
            *compiler, "-std=gnu11", "-Wall", "-Wextra", "-Werror",
            "-Wno-unused-parameter", "-I", out, ROOT / "tests/driver-regressions.c",
            "-o", executable,
        ], check=True)
        subprocess.run([executable], check=True)


if __name__ == "__main__":
    main()
