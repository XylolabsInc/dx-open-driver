/* SPDX-License-Identifier: GPL-2.0-only */
/* Copyright (c) 2026 Jiyong Youn (hletrd), Xylolabs Inc. */

#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/* Deterministic kernel stubs. The tests drive wakeups and deferred work. */
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int wait_queue_head_t;

#define __iomem
#define BIT(n) (1U << (n))
#define U16_MAX UINT16_MAX
#define U32_MAX UINT32_MAX
#define GFP_KERNEL 0
#define ERESTARTSYS 512
#define EDMA_ST_IDLE 0
#define EDMA_REQ_NONE 0
#define PCI_STD_NUM_BARS 6
#define PCI_VENDOR_ID 0
#define PCI_COMMAND 4
#define PCI_COMMAND_MEMORY BIT(1)
#define PCI_COMMAND_MASTER BIT(2)
#define PCI_EXP_LNKCAP 0x0c
#define PCI_EXP_LNKCAP_DLLLARC BIT(20)
#define PCI_EXP_LNKSTA 0x12
#define PCI_EXP_LNKSTA_DLLLA BIT(13)
#define PCI_EXP_LNKSTA_CLS 0x0f
#define PCI_EXP_LNKSTA_NLW 0x3f0
#define PCI_EXP_LNKSTA_NLW_SHIFT 4
#define PCIBIOS_SUCCESSFUL 0
#define DX_HEALTH_INTERVAL_MS 200
#define DX_LINK_VALIDATION_TIMEOUT_MS 300
#define DX_RECOVERY_REASON_FW_TIMEOUT 1
#define MAX_PCIE_CH_NUM 3
#define MAX_DEV_NUM 8
#define NSEC_PER_USEC 1000
#define MODULE_NAME "dxrt"

enum dx_link_state { DX_LINK_UNKNOWN, DX_LINK_UP, DX_LINK_DOWN,
                     DX_LINK_RECOVERING, DX_LINK_DEGRADED };
enum { DX_DEV_LIVE, DX_DEV_AER_RESET, DX_DEV_RECOVERING, DX_DEV_REMOVING };
enum { DX_PCIE_LINK_EV_DOWN, DX_PCIE_LINK_EV_UP };
enum { DX_NORMAL_QUEUE0, DX_NORMAL_QUEUE1, DX_NORMAL_QUEUE2, DX_HIGH_QUEUE };
enum { DX_STD, DX_ACC };
typedef enum { DXRT_STATE_READY, DXRT_STATE_RECOVERING,
               DXRT_STATE_TRANSPORT_OK, DXRT_STATE_WAITING_USER } dxrt_dev_state_t;

#define READ_ONCE(x) (x)
#define WRITE_ONCE(x, value) ((x) = (value))
#define smp_load_acquire(p) (*(p))
#define smp_mb() ((void)0)
#define smp_mb__after_atomic() ((void)0)
#define EXPORT_SYMBOL_GPL(name)
#define atomic_read(p) (*(p))
#define atomic_set(p, value) (*(p) = (value))
#define atomic_inc(p) (++*(p))
#define atomic_long_inc_return(p) (++*(p))
#define atomic64_read(p) (*(p))
#define refcount_inc(p) (++*(p))
#define refcount_set(p, value) (*(p) = (value))
#define refcount_dec_and_test(p) (--*(p) == 0)
#define spin_lock_irqsave(lock, flags) ((flags) = 0)
#define spin_unlock_irqrestore(lock, flags) ((void)(flags))
#define container_of(ptr, type, member) ((type *)((char *)(ptr) - offsetof(type, member)))
#define pr_info(...) ((void)0)
#define pr_info_ratelimited(...) ((void)0)
#define pr_warn(...) ((void)0)
#define pr_err(...) ((void)0)
#define pci_info(pdev, ...) ((void)(pdev))
#define pci_err(pdev, ...) ((void)(pdev))
#define kfree(ptr) mock_free(ptr)
#define kzalloc(size, flags) calloc(1, size)

static int atomic_cmpxchg(int *p, int old, int value)
{
    int previous = *p;

    if (previous == old)
        *p = value;
    return previous;
}

struct device {
    int usage_count;
    bool fail_action;
    void (*release)(void *);
    void *release_data;
};

struct pci_saved_state { u16 command; };
struct pci_dev {
    struct device dev;
    struct dw_edma_chip *chip;
    struct pci_dev *bridge;
    bool disconnected, offline, pcie, no_d3cold, state_saved;
    u16 vendor, config_vendor, command, saved_command, linkstat;
    u32 linkcap;
    int save_error, saved, restored, loaded;
};

struct kref { int count; };
struct completion { bool done; };
struct mutex { bool locked; };
struct dma_chan { struct dw_edma_chan *channel; };
struct virt_dma_chan { int lock; };
struct dw_edma_chan {
    struct dw_edma_chip *chip;
    struct virt_dma_chan vc;
    wait_queue_head_t *transfer_wq;
    bool hw_err, aborted, fast_dirty, configured;
    u64 done_isr_cnt, done_replay_cnt, done_status_seen_cnt;
    int request, status;
    u32 hw_status;
};
struct dx_dma_io_cb { bool fast; unsigned int spin_us; };
struct dw_edma_done { bool done; };
struct dw_edma_info {
    struct dx_dma_io_cb *cb;
    struct dw_edma_done dma_done;
    wait_queue_head_t done_wait;
};

struct dx_pcie_msg { void *notify; };
struct dw_edma {
    struct pci_dev *pdev;
    struct pci_saved_state *probe_state;
    struct kref lifetime;
    bool restore_d3cold, published, shutting_down, resume_handshake;
    int dev_state, link_state, recovery_epoch, io_users, idx, dx_ver;
    int background_recovery_paused, link_health_enabled, ref_count;
    int health_work, recovery_work;
    long fast_qs_started;
    struct completion io_drained;
    struct mutex wr_lock;
    void *shadow_wq, *xpdev;
    int wr_ch_cnt, rd_ch_cnt;
    struct dw_edma_chan *chan;
    struct dma_chan *wr_dma_chan[2], *rd_dma_chan[2];
    struct { int ch_lock; bool ch_in_use; } wr_dma_chan_locks[2], rd_dma_chan_locks[2];
    struct { void *vaddr; } npu_region[1];
    struct dx_pcie_msg *dx_msg;
};
struct dw_edma_chip { struct dw_edma *dw; };
struct bar { int bar; };
struct dw_edma_pcie_data {
    struct bar rg, iatu, users[2], ll_wr[2], ll_rd[2];
    int user_reg_cnt, wr_ch_cnt, rd_ch_cnt;
};

typedef struct { u32 enable; } dxrt_queue_t;
typedef struct { int unused; } dxrt_message_t;
struct dxrt_file_ctx { struct dw_edma *binding; };
struct dxdev {
    int id, type, dev_state, recovering, last_recovery_reason, recovery_epoch;
    struct mutex recovery_mutex, request_queue_mutex, request_queue1_mutex;
    struct mutex request_queue2_mutex, request_high_queue_mutex;
    dxrt_queue_t *request_queue, *request_queue1, *request_queue2, *request_high_queue;
    bool fast_ack_due[3];
    wait_queue_head_t response_wq[MAX_PCIE_CH_NUM + 1], event_wq;
};

static struct dw_edma *binding;
static struct dw_edma_info *waiter;
static int identity_frees, down_events, up_events, engine_stops, dma_removes;
static int registry_purges, health_delay, reinit_result, endpoint_reset_result;
static unsigned long jiffies;
static unsigned int writes, mapped_bars;
static int failed_bar = -1;

static void mock_free(void *ptr)
{
    if (ptr)
        identity_frees++;
    free(ptr);
}

static void kref_init(struct kref *ref) { ref->count = 1; }
static void kref_get(struct kref *ref) { assert(ref->count > 0); ref->count++; }
static void kref_put(struct kref *ref, void (*release)(struct kref *))
{
    assert(ref->count > 0);
    if (--ref->count == 0)
        release(ref);
}

#define list_for_each_entry(pos, head, member) for ((pos) = binding; (pos); (pos) = NULL)
static struct dw_edma *dx_dev_list_get(int id)
{
    return binding && binding->idx == id ? binding : NULL;
}
static void dx_dev_list_remove(struct dw_edma *dw) { assert(binding == dw); binding = NULL; }
static void init_completion(struct completion *c) { c->done = false; }
static void complete(struct completion *c) { c->done = true; }
static void wait_for_completion(struct completion *c);
static void mutex_lock(struct mutex *lock) { assert(!lock->locked); lock->locked = true; }
static void mutex_unlock(struct mutex *lock) { assert(lock->locked); lock->locked = false; }

static void pm_runtime_get_noresume(struct device *dev) { dev->usage_count++; }
static void pm_runtime_put_noidle(struct device *dev) { assert(dev->usage_count > 0); dev->usage_count--; }
static void pci_d3cold_enable(struct pci_dev *pdev) { pdev->no_d3cold = false; }
static void pci_d3cold_disable(struct pci_dev *pdev) { pdev->no_d3cold = true; }
static int devm_add_action_or_reset(struct device *dev, void (*release)(void *), void *data)
{
    if (dev->fail_action) {
        release(data);
        return -ENOMEM;
    }
    dev->release = release;
    dev->release_data = data;
    return 0;
}

static bool pci_dev_is_disconnected(struct pci_dev *pdev) { return pdev->disconnected; }
static bool pci_channel_offline(struct pci_dev *pdev) { return pdev->offline; }
static bool pci_is_pcie(struct pci_dev *pdev) { return pdev->pcie; }
static struct pci_dev *pci_upstream_bridge(struct pci_dev *pdev) { return pdev->bridge; }
static struct dw_edma_chip *pci_get_drvdata(struct pci_dev *pdev) { return pdev->chip; }
static void pci_set_drvdata(struct pci_dev *pdev, struct dw_edma_chip *chip) { pdev->chip = chip; }

static int pci_read_config_word(struct pci_dev *pdev, int reg, u16 *value)
{
    assert(reg == PCI_VENDOR_ID || reg == PCI_COMMAND);
    *value = reg == PCI_VENDOR_ID ? pdev->config_vendor : pdev->command;
    return pdev->disconnected ? -EIO : 0;
}

static int pcie_capability_read_word(struct pci_dev *pdev, int reg, u16 *value)
{
    assert(reg == PCI_EXP_LNKSTA);
    *value = pdev->linkstat;
    return 0;
}

static int pcie_capability_read_dword(struct pci_dev *pdev, int reg, u32 *value)
{
    assert(reg == PCI_EXP_LNKCAP);
    *value = pdev->linkcap;
    return 0;
}

static void pci_set_master(struct pci_dev *pdev) { pdev->command |= PCI_COMMAND_MASTER; }
static void pci_clear_master(struct pci_dev *pdev) { pdev->command &= ~PCI_COMMAND_MASTER; }
static void pci_free_irq_vectors(struct pci_dev *pdev) {}
static int pci_save_state(struct pci_dev *pdev)
{
    if (pdev->save_error)
        return pdev->save_error;
    pdev->saved_command = pdev->command;
    pdev->state_saved = true;
    pdev->saved++;
    return 0;
}
static int pci_load_saved_state(struct pci_dev *pdev, struct pci_saved_state *snapshot)
{
    pdev->saved_command = snapshot->command;
    pdev->state_saved = true;
    pdev->loaded++;
    return 0;
}
static void pci_restore_state(struct pci_dev *pdev)
{
    if (pdev->state_saved) {
        pdev->command = pdev->saved_command;
        pdev->state_saved = false;
        pdev->restored++;
    }
}

static const char *pci_name(struct pci_dev *pdev) { return "dx-m1"; }
static void *pcim_iomap_region(struct pci_dev *pdev, int bar, const char *name)
{
    static u32 regions[PCI_STD_NUM_BARS];

    assert(!(mapped_bars & BIT(bar)));
    mapped_bars |= BIT(bar);
    return bar == failed_bar ? (void *)(intptr_t)-ENOMEM : &regions[bar];
}
#define IS_ERR(ptr) ((uintptr_t)(ptr) >= (uintptr_t)-4095)
#define PTR_ERR(ptr) ((intptr_t)(ptr))
#define dev_err_probe(dev, err, ...) ((void)(dev), (err))

static void wake_up(wait_queue_head_t *wq) { (*wq)++; }
#define wake_up_interruptible(wq) wake_up(wq)
static void dx_pcie_notify_link_event(int id, int event)
{
    if (event == DX_PCIE_LINK_EV_DOWN)
        down_events++;
    else {
        assert(event == DX_PCIE_LINK_EV_UP);
        up_events++;
    }
}
static void dx_pcie_send_stable_check(int id) {}
static void dx_pcie_set_init_completed(int id) {}
static void flush_workqueue(void *wq) {}
#define system_freezable_power_efficient_wq NULL
#define cancel_delayed_work_sync(work) ((void)(work))
#define cancel_work_sync(work) ((void)(work))
#define queue_delayed_work(wq, work, delay) (health_delay = (delay))
#define msecs_to_jiffies(ms) ((unsigned long)(ms))
#define time_before(a, b) ((a) < (b))
#define time_after_eq(a, b) ((a) >= (b))
static void msleep(unsigned int ms) { jiffies += ms; }
static u64 ktime_get_ns(void) { return jiffies++; }
#define fatal_signal_pending(task) false
#define need_resched() false
#define cpu_relax() ((void)0)
#define min(a, b) ((a) < (b) ? (a) : (b))
#define wait_event_timeout(wq, condition, wait) ((condition) ? (long)(wait) : (msleep(wait), 0L))
#define wait_event_interruptible_timeout(wq, condition, wait) wait_event_timeout(wq, condition, wait)

static void xpdev_release_interfaces(void *xpdev) {}
static void dx_dma_sysfs_device_remove(struct pci_dev *pdev) {}
static void dx_dma_sysfs_device_release(struct pci_dev *pdev) {}
static void dw_edma_v0_core_off(struct dw_edma *dw)
{
    assert(!dw->pdev->disconnected && (dw->pdev->command & PCI_COMMAND_MEMORY));
    engine_stops++;
}
static void dw_edma_thread_exit(int id) { assert(binding->io_drained.done); }
static void dw_edma_dma_deallocation(struct dma_chan **ch) {}
static void dx_dma_remove(struct dw_edma_chip *chip, bool mmio_safe)
{
    assert(chip->dw->io_drained.done);
    assert(mmio_safe == (engine_stops != 0));
    dma_removes++;
}
static void dx_buf_registry_del_device(int id)
{
    assert(dma_removes == 1);
    assert(binding->pdev->disconnected || !(binding->pdev->command & PCI_COMMAND_MASTER));
    registry_purges++;
}
static void dx_fast_quiesced(struct dw_edma *dw, long seq)
{
    if (seq == LONG_MAX)
        assert(registry_purges == 1);
}
static struct dw_edma_chan *dchan2dw_edma_chan(struct dma_chan *chan) { return chan->channel; }
static unsigned int timeout = 500;
static int dw_edma_v0_core_edma_restore(struct dw_edma *dw) { return reinit_result; }

static int dmaengine_terminate_all(struct dma_chan *chan) { return 0; }
static int dw_edma_v0_core_ch_status_checked(struct dw_edma_chan *chan, u32 *status)
{
    if (chan->hw_status == U32_MAX)
        return -ENODEV;
    *status = chan->hw_status;
    return 0;
}
static int dw_edma_v0_core_pcie_reset(struct dw_edma *dw) { return endpoint_reset_result; }
struct list_head { int unused; };
#define LIST_HEAD(name) struct list_head name = {}
static bool list_empty(struct list_head *list) { return true; }
static void vchan_synchronize(struct virt_dma_chan *chan) {}
static void vchan_get_all_descriptors(struct virt_dma_chan *chan, struct list_head *list) {}
static void vchan_dma_desc_free_list(struct virt_dma_chan *chan, struct list_head *list) {}

static void writel(u32 value, void *addr) { *(u32 *)addr = value; writes++; }
static void clear_queue_list(struct dxdev *dev) {}
static void dx_pcie_clear_response_queue(int id) {}
static void dx_pcie_clear_event_response(int id) {}
static void dxrt_clear_all_pending(struct dxdev *dev) {}
static void dxrt_disable_queue(dxrt_queue_t *q) { writel(0, &q->enable); }
static void dxrt_enable_queue(dxrt_queue_t *q) { writel(1, &q->enable); }
static int dxrt_wait_fw_reboot_complete(struct dxdev *dev, dxrt_message_t *msg,
                                       struct dxrt_file_ctx *ctx)
{
    return 0;
}

#include "driver-under-test.h"

static struct pci_dev endpoint(void)
{
    return (struct pci_dev) {
        .vendor = 0x1ff4, .config_vendor = 0x1ff4, .pcie = true,
        .command = PCI_COMMAND_MEMORY | PCI_COMMAND_MASTER,
        .linkstat = 3 | (4 << PCI_EXP_LNKSTA_NLW_SHIFT),
    };
}

static void wait_for_completion(struct completion *c)
{
    struct dma_chan chan = { .channel = binding->chan };

    assert(down_events == 1 && waiter->done_wait == 1 && !c->done);
    assert(dw_edma_wait_done(waiter, &chan, 0, false) > 0);
    assert(binding->chan->hw_err && binding->recovery_epoch == 1);
    dx_pcie_io_end(binding);
    assert(c->done);
}

static void remove_device(bool unplugged)
{
    struct pci_dev pdev = endpoint();
    struct dw_edma dw = { .pdev = &pdev, .wr_ch_cnt = 1, .rd_ch_cnt = 1 };
    struct dw_edma_chip chip = { .dw = &dw };
    struct dw_edma_info info = {};
    struct dw_edma_chan channels[2] = {
        { .chip = &chip, .transfer_wq = &info.done_wait }, { .chip = &chip },
    };

    pdev.chip = &chip;
    pdev.disconnected = unplugged;
    dw.chan = channels;
    binding = &dw;
    waiter = &info;
    down_events = engine_stops = dma_removes = registry_purges = 0;
    dx_dev_publish(&dw);
    assert(dx_pcie_io_begin(dw.idx, &dw) == &dw);
    dx_dma_pcie_remove(&pdev);
    assert(!binding && dw.dev_state == DX_DEV_REMOVING && channels[1].hw_err);
    assert(engine_stops == !unplugged && registry_purges == 1);
}

static void test_lifetime(void)
{
    struct pci_dev pdev = endpoint();
    struct dw_edma_chip chip = {};
    struct dw_edma *file_binding;
    struct dw_edma replacement = {};

    pdev.chip = &chip;
    identity_frees = 0;
    assert(probe_binding(&pdev, &file_binding) == 0);
    binding = file_binding;
    dx_dev_publish(binding);
    dx_pcie_get(file_binding); /* The open RT file holds this reference. */
    dx_dev_unpublish(binding);
    pdev.dev.release(pdev.dev.release_data);
    assert(!identity_frees && dx_pcie_detached(file_binding));
    binding = &replacement;
    dx_dev_publish(binding);
    assert(!dx_pcie_io_begin(0, file_binding));
    assert(dx_pcie_io_begin(0, NULL) == &replacement);
    dx_pcie_io_end(&replacement);
    dx_pcie_put(file_binding);
    assert(identity_frees == 1);
    binding = NULL;
}

static void test_runtime_pm(void)
{
    struct pci_dev pdev = endpoint();
    struct dw_edma_chip chip = {};
    struct dw_edma *dw;

    pdev.chip = &chip;
    assert(probe_binding(&pdev, &dw) == 0);
    assert(pdev.dev.usage_count == 1 && pdev.no_d3cold);
    pdev.dev.release(pdev.dev.release_data);
    assert(!pdev.dev.usage_count && !pdev.no_d3cold);

    pdev.no_d3cold = true;
    pdev.dev.fail_action = true;
    assert(probe_binding(&pdev, &dw) == -ENOMEM);
    assert(!pdev.dev.usage_count && pdev.no_d3cold);
}

static void test_repeat_restore(void)
{
    struct pci_dev pdev = endpoint();
    struct pci_saved_state snapshot = { .command = pdev.command };
    struct dw_edma dw = { .pdev = &pdev, .probe_state = &snapshot };

    assert(pci_save_state(&pdev) == 0);
    pdev.command = 0;
    assert(dx_restore_pci_state(&dw) == 0 && pdev.state_saved);
    pdev.command = 0;
    assert(dx_restore_pci_state(&dw) == 0 && pdev.state_saved);
    assert(pdev.restored == 2 && pdev.saved == 3 && !pdev.loaded);

    pdev.command = 0;
    pdev.save_error = -EIO;
    assert(dx_restore_pci_state(&dw) == -EIO && !pdev.state_saved);
    pdev.save_error = 0;
    pdev.command = 0;
    assert(dx_restore_pci_state(&dw) == 0 && pdev.state_saved && pdev.loaded == 1);
    assert(pdev.command == snapshot.command);
}

static void test_failed_reset(void)
{
    struct pci_dev pdev = endpoint();
    struct dw_edma dw = { .pdev = &pdev, .dev_state = DX_DEV_LIVE, .link_state = DX_LINK_UP,
                          .background_recovery_paused = 1, .link_health_enabled = 1 };
    struct dw_edma_chip chip = { .dw = &dw };
    struct dw_edma_chan chan = { .hw_status = 2 };
    struct dxrt_file_ctx ctx = { .binding = &dw };
    dxrt_queue_t queue = {};
    dxrt_message_t msg = {};
    struct dxdev dev = { .type = DX_ACC, .request_high_queue = &queue };

    pdev.chip = &chip;
    up_events = 0;
    reinit_result = -EIO;
    dx_dma_pcie_reset_done(&pdev);
    assert(dw.link_state == DX_LINK_DOWN && !up_events && health_delay == 0);
    assert(!dx_pcie_ready(&dw) && !dw.background_recovery_paused);
    reinit_result = 0;
    assert(dx_dma_full_reinit(&dw) == 0 && dx_pcie_ready(&dw) && up_events == 1);

    binding = &dw;
    dw.wr_ch_cnt = dw.ref_count = 1;
    dw.chan = &chan;
    endpoint_reset_result = -EIO;
    writes = 0;
    assert(dxrt_recovery_device(&dev, &msg, &ctx) == -EIO);
    assert(dw.dev_state == DX_DEV_AER_RESET && dw.link_state == DX_LINK_DOWN);
    assert(!writes && dev.recovering && dev.dev_state == DXRT_STATE_RECOVERING);

    assert(dx_dma_full_reinit(&dw) == 0);
    endpoint_reset_result = 0;
    dev.dev_state = DXRT_STATE_READY;
    assert(dxrt_recovery_device(&dev, &msg, &ctx) == 0);
    assert(dx_pcie_ready(&dw) && writes == 2 && queue.enable == 1);

    dw.ref_count = 0;
    chan.hw_status = U32_MAX;
    writes = 0;
    assert(dxrt_recovery_device(&dev, &msg, &ctx) == -EIO);
    assert(dw.link_state == DX_LINK_DOWN && !dx_pcie_ready(&dw) && !writes);
    binding = NULL;
}

static void test_bridge_dllla(void)
{
    struct pci_dev pdev = endpoint();
    struct pci_dev bridge = { .pcie = true, .linkcap = PCI_EXP_LNKCAP_DLLLARC };
    struct dw_edma dw = { .pdev = &pdev };

    pdev.bridge = &bridge;
    assert(dx_pcie_check_link_health(&dw) == DX_LINK_DOWN);
    bridge.linkstat = PCI_EXP_LNKSTA_DLLLA;
    assert(dx_pcie_check_link_health(&dw) == DX_LINK_UP);
    pdev.linkstat |= PCI_EXP_LNKSTA_DLLLA;
    bridge.linkstat = 0;
    assert(dx_pcie_check_link_health(&dw) == DX_LINK_DOWN);
    bridge.linkcap = 0;
    assert(dx_pcie_check_link_health(&dw) == DX_LINK_UP);
    pdev.config_vendor = U16_MAX;
    assert(dx_pcie_check_link_health(&dw) == DX_LINK_DOWN);
}

static void test_high_queue(void)
{
    static u32 ram[0x10000 / sizeof(u32)];
    u32 notify[0x40 / sizeof(u32)] = {};
    struct pci_dev pdev = endpoint();
    struct dx_pcie_msg mailbox = { .notify = notify };
    struct dw_edma dw = { .pdev = &pdev, .dx_ver = 3, .dev_state = DX_DEV_LIVE,
                          .link_state = DX_LINK_UP, .dx_msg = &mailbox };
    const unsigned int offsets[] = { 0x8000, 0x8a00, 0x9400, 0x9e00 };
    unsigned char *base = (unsigned char *)ram;

    binding = &dw;
    dw.npu_region[0].vaddr = ram;
    assert(dx_pcie_set_message_ram_offs(&dw) == 0);
    for (u32 queue = DX_NORMAL_QUEUE0; queue <= DX_HIGH_QUEUE; queue++)
        assert(dx_pcie_get_request_queue(0, queue) == base + offsets[queue]);
    assert(dx_fast_notify(&dw, DX_HIGH_QUEUE, 1) == 0 && notify[0x38 / sizeof(u32)] == 1);
    assert(dx_fast_notify(&dw, DX_HIGH_QUEUE, 0) == 0 && notify[0x3c / sizeof(u32)] == 1);
    binding = NULL;
}

static void test_bar_mapping(void)
{
    struct pci_dev pdev = endpoint();
    struct dw_edma_pcie_data data = {
        .rg = { 2 }, .iatu = { 2 }, .users = { { 3 }, { 4 } }, .user_reg_cnt = 2,
        .ll_wr = { { 0 } }, .wr_ch_cnt = 1, .ll_rd = { { 0 } }, .rd_ch_cnt = 1,
    };
    void *bars[PCI_STD_NUM_BARS] = {};

    mapped_bars = 0;
    assert(probe_bars(&pdev, data, bars) == 0);
    assert(mapped_bars == (BIT(0) | BIT(2) | BIT(3) | BIT(4)));
    assert(bars[0] && bars[2] && bars[3] && bars[4] && !bars[1] && !bars[5]);
    mapped_bars = 0;
    failed_bar = 3;
    assert(probe_bars(&pdev, data, bars) == -ENOMEM);
    assert(mapped_bars == (BIT(0) | BIT(2) | BIT(3)));
}

int main(void)
{
    remove_device(true);
    puts("PASS 1 surprise removal wakes DMA and RT without BAR access");
    remove_device(false);
    puts("PASS 2 DMA quiesces before registry purge");
    test_lifetime();
    puts("PASS 3 an open file retains its detached binding");
    test_runtime_pm();
    puts("PASS 4 runtime PM reference survives until detach and unwinds on failure");
    test_repeat_restore();
    puts("PASS 5 repeat PCI restore and probe snapshot fallback");
    test_failed_reset();
    puts("PASS 6 failed reset keeps I/O fenced and permits retry");
    test_bridge_dllla();
    puts("PASS 7 DLLLA comes from a reporting upstream port");
    test_high_queue();
    puts("PASS 8 high queue maps to BAR3 + 0x9e00 and uses its doorbells");
    test_bar_mapping();
    puts("PASS 9 each BAR maps once and probe returns mapping errors");
    return 0;
}
