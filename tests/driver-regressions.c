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
#include <string.h>

typedef unsigned int uint; /* the kernel has it, macOS headers may not */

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
#define DX_RECOVERY_REASON_LINK_FLAP 2
#define DX_RECOVERY_STARTED 1
#define MAX_PCIE_CH_NUM 3
#define MAX_DEV_NUM 8
#define NSEC_PER_USEC 1000
#define MODULE_NAME "dxrt"
#define DX_EVENT_QUEUE_SIZE 2
#define DXRT_MOD_VERSION_NUMBER 1
#define DXRT_RUNTIME_VERSION_SUFFIX "stub"
#define DX_DLMSG_READY_RTOS_BOOTED BIT(0)
#define DX_DLMSG_READY_MAILBOX_READY BIT(3)
#define DX_DLMSG_READY_QUEUE_V2 BIT(4)
#define DX_NORMAL_QUEUE_MAX 2
#define __user
#define __free(name) __attribute__((cleanup(end_io)))

enum dx_link_state { DX_LINK_UNKNOWN, DX_LINK_UP, DX_LINK_DOWN,
                     DX_LINK_RECOVERING, DX_LINK_DEGRADED };
enum { DX_DEV_LIVE, DX_DEV_AER_RESET, DX_DEV_RECOVERING, DX_DEV_REMOVING };
enum { DX_PCIE_LINK_EV_DOWN, DX_PCIE_LINK_EV_UP };
enum { DX_NORMAL_QUEUE0, DX_NORMAL_QUEUE1, DX_NORMAL_QUEUE2, DX_HIGH_QUEUE };
enum { DX_STD, DX_ACC };
typedef enum { DXRT_STATE_READY, DXRT_STATE_RECOVERING,
               DXRT_STATE_TRANSPORT_OK, DXRT_STATE_FW_HANG,
               DXRT_STATE_WAITING_USER, DXRT_STATE_PERM_FAIL } dxrt_dev_state_t;
typedef int dx_pcie_link_event_t;
enum { DXRT_EVENT_ERROR = 1 };
enum { ERR_NONE, NTFY_NONE };

#define READ_ONCE(x) (x)
#define WRITE_ONCE(x, value) ((x) = (value))
#define smp_load_acquire(p) (*(p))
#define smp_mb() ((void)0)
#define smp_mb__after_atomic() ((void)0)
#define EXPORT_SYMBOL_GPL(name)
#define module_param_named(name, value, type, mode)
#define MODULE_PARM_DESC(name, description)
#define atomic_read(p) (*(p))
#define atomic_set(p, value) (*(p) = (value))
#define atomic_inc(p) (++*(p))
#define atomic_inc_return(p) atomic_inc(p)
#define atomic_dec(p) (--*(p))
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
#define pr_debug(...) ((void)0)
#define pr_warn_ratelimited(...) ((void)0)
#define dbg_irq(...) ((void)0)
#define pci_info(pdev, ...) ((void)(pdev))
#define pci_err(pdev, ...) ((void)(pdev))
#define kfree(ptr) mock_free(ptr)
#define kzalloc(size, flags) calloc(1, size)

struct device {
    int usage_count;
    bool fail_action;
    void (*release)(void *);
    void *release_data;
};

struct pci_saved_state { u16 command; };
struct pci_bus { struct pci_dev *self; };
struct pci_dev {
    struct device dev;
    struct dw_edma_chip *chip;
    struct pci_dev *bridge;
    struct pci_bus *bus;
    bool disconnected, offline, pcie, no_d3cold, state_saved;
    u16 vendor, config_vendor, command, saved_command, linkstat;
    u32 linkcap;
    int save_error, saved, restored, loaded;
};

struct kref { int count; };
struct completion { bool done; };
struct mutex { bool locked; };
struct delayed_work {
    bool pending, disabled;
    void (*finish_running)(struct delayed_work *);
};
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

typedef struct {
    int event_type;
    struct {
        int err_code, rt_driver_version, pcie_driver_version, bus, dev, func, speed, width;
        char rt_driver_version_suffix[40];
    } dx_rt_err;
    struct { int ntfy_code; } dx_rt_ntfy_throt;
} dx_pcie_dev_event_t;
struct deepx_pcie_info { int driver_version, bus, dev, func, speed, width; };
struct dx_pcie_msg {
    void *notify;
    int event_lock;
    struct {
        int head, tail, count;
        dx_pcie_dev_event_t entries[DX_EVENT_QUEUE_SIZE];
    } event_queue;
};
struct dx_dma_user_irq {
    int events_irq, events_lock;
    wait_queue_head_t events_wq;
};
struct dx_edma_irq { struct dx_dma_user_irq user_irqs[1], user_irq; };
struct msi_msg { int unused; };
struct dw_edma {
    struct pci_dev *pdev;
    struct pci_saved_state *probe_state;
    struct kref lifetime;
    bool restore_d3cold, published, shutting_down, resume_handshake;
    int dev_state, link_state, recovery_epoch, io_users, idx, dx_ver;
    int background_recovery_paused, link_health_enabled, ref_count;
    struct delayed_work health_work, recovery_work;
    long fast_qs_started;
    struct completion io_drained;
    struct mutex wr_lock;
    void *shadow_wq, *xpdev;
    int wr_ch_cnt, rd_ch_cnt;
    int nr_irqs, dma_irqs, event_irq_idx;
    struct dx_edma_irq *irq;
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

typedef struct { u32 enable; struct mutex *host_lock; } dxrt_queue_t;
typedef struct { void *data; size_t size; } dxrt_message_t;
typedef struct { u32 req_id; } dxrt_request_acc_t;
typedef struct { u32 ready_flags; } dx_download_msg;
typedef struct { u32 payload; } dxrt_device_message_t;
struct vm_area_struct;
struct inode { int minor; int *i_cdev; };
struct file { struct inode *f_inode; void *private_data; };
struct dxrt_file_ctx {
    struct dw_edma *binding;
    struct dxdev *dx;
    int terminating, owner_tgid, fast_gate;
};
struct dxdev {
    int cdev, open_files, error, notify, error_lock;
    struct { int req_id; } response;
    struct { int irq_event; } *npu;
    int id, type, dev_state, recovering, last_recovery_reason, recovery_epoch;
    int response_pending[MAX_PCIE_CH_NUM + 1], late_ready_epoch;
    struct delayed_work recovery_ready_work, late_ready_work;
    bool late_need_drop;
    unsigned long late_ready_deadline;
    dx_download_msg *dl;
    dxrt_device_message_t *msg;
    struct mutex msg_lock;
    struct mutex recovery_mutex, request_queue_mutex, request_queue1_mutex;
    struct mutex request_queue2_mutex, request_high_queue_mutex;
    dxrt_queue_t *request_queue, *request_queue1, *request_queue2, *request_high_queue;
    bool fast_ack_due[3];
    wait_queue_head_t response_wq[MAX_PCIE_CH_NUM + 1], event_wq;
};

static struct dw_edma *binding;
static struct dw_edma_info *waiter;
static int identity_frees, down_events, up_events, engine_stops, dma_removes;
static int registry_purges, health_delay;
static unsigned long jiffies;
static void (*after_sleep)(void);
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
static bool atomic_add_unless(int *value, int delta, int unless)
{
    if (*value == unless)
        return false;
    *value += delta;
    return true;
}

static const struct { int tgid; } mock_task = { .tgid = 7 };
#define current (&mock_task)
static int iminor(struct inode *inode) { return inode->minor; }
static void init_rwsem(int *lock) { *lock = 0; }
static void end_io(struct dw_edma **dw);
static int dx_sgdma_ready_for_channel_alloc(struct dw_edma *dw, int id);
static int dx_sgdma_init(int id)
{
    return dx_sgdma_ready_for_channel_alloc(dx_dev_list_get(id), id);
}
static void dxrt_bind_pcie_resources(struct dxdev *dev, bool clear_queues) {}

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
static void flush_workqueue(void *wq) {}
#define system_freezable_power_efficient_wq NULL
#define cancel_work_sync(work) ((void)(work))
static bool cancel_delayed_work(struct delayed_work *work)
{
    bool pending = work->pending;

    work->pending = false;
    return pending;
}

static bool cancel_delayed_work_sync(struct delayed_work *work)
{
    bool pending = cancel_delayed_work(work);

    if (work->finish_running) {
        work->finish_running(work);
        work->finish_running = NULL;
    }
    return pending;
}

static void disable_delayed_work_sync(struct delayed_work *work)
{
    work->disabled = true;
    cancel_delayed_work_sync(work);
}

static bool queue_delayed_work(void *wq, struct delayed_work *work, unsigned long delay)
{
    assert(wq == system_freezable_power_efficient_wq);
    if (work->disabled || work->pending)
        return false;
    health_delay = delay;
    work->pending = true;
    return true;
}

static void mod_delayed_work(void *wq, struct delayed_work *work, unsigned long delay)
{
    cancel_delayed_work(work);
    queue_delayed_work(wq, work, delay);
}

#define msecs_to_jiffies(ms) ((unsigned long)(ms))
#define time_before(a, b) ((a) < (b))
#define time_after(a, b) ((a) > (b))
#define time_after_eq(a, b) ((a) >= (b))
static void msleep(unsigned int ms)
{
    jiffies += ms;
    if (after_sleep)
        after_sleep();
}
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

static void writel(u32 value, void *addr) { *(u32 *)addr = value; writes++; }

static unsigned int v1_enqueues, v2_enqueues, queue_acks, lock_doorbells, request_doorbells;
static unsigned int mailbox_reads;
static unsigned int dxrt_fw_reboot_ready_timeout_ms = 30000;
static unsigned int dxrt_late_ready_window_ms = 120000;

static u32 cmpxchg(u32 *value, u32 expected, u32 desired)
{
    u32 before = *value;

    if (before == expected)
        *value = desired;
    return before;
}

static bool dx_dlmsg_rtos_up(dx_download_msg *dl)
{
    return dl && (dl->ready_flags & DX_DLMSG_READY_RTOS_BOOTED);
}

static u32 dx_dlmsg_ready_flags(dx_download_msg *dl) { return dl->ready_flags; }
static bool dxrt_is_queue_full(dxrt_queue_t *queue) { return false; }
static int dxrt_lock_queue(dxrt_queue_t *queue) { return 1; }
static int dxrt_lock_check(dxrt_queue_t *queue) { return 1; }
static void dxrt_unlock_queue(dxrt_queue_t *queue) {}
static int dxrt_enqueue(dxrt_queue_t *queue, dxrt_request_acc_t *req)
{
    assert(queue->host_lock->locked);
    v1_enqueues++;
    return 0;
}

static int dxrt_enqueue_v2(dxrt_queue_t *queue, dxrt_request_acc_t *req)
{
    assert(queue->host_lock->locked);
    v2_enqueues++;
    return 0;
}

static int dxrt_enqueue_irq_done(dxrt_queue_t *queue) { queue_acks++; return 0; }
static int dx_pcie_notify_req_to_device(int id, int queue, int lock)
{
    if (lock)
        lock_doorbells++;
    else
        request_doorbells++;
    return 0;
}

static bool down_write_trylock(int *lock)
{
    if (*lock)
        return false;
    *lock = 1;
    return true;
}

static void up_write(int *lock) { *lock = 0; }
static long fast_command(struct dxrt_file_ctx *ctx, unsigned int cmd, unsigned long arg)
{
    assert(ctx->fast_gate);
    return 0;
}

static bool dx_dlmsg_mailbox_ready(dx_download_msg *dl)
{
    mailbox_reads++;
    return dl->ready_flags & DX_DLMSG_READY_MAILBOX_READY;
}

#define DXRT_MSG_DATA_ADDR(dev) ((dev)->msg)
static int dxrt_copy_from_user_io(int id, void *dst, void *src, size_t size) { return 0; }
static void dxrt_msg_to_dev(struct dxdev *dev, dxrt_message_t *msg) { assert(dev->msg_lock.locked); }
static void dx_pcie_notify_msg_to_device(int id) {}
static void dx_pcie_set_init_completed(int id) {}
static void dx_pcie_clear_response_queue(int id) {}
static void dx_pcie_clear_event_response(int id) {}
static void dxrt_clear_all_pending(struct dxdev *dev) {}
static void clear_queue_list(struct dxdev *dev) {}
static void emit_recovery_event(struct dxdev *dev, int event, u32 reason) {}
static int dx_pcie_reset_dma_channels(int id) { return 0; }
static void dxrt_enable_queue(dxrt_queue_t *queue) { queue->enable = 1; }
static void dxrt_disable_queue(dxrt_queue_t *queue) { queue->enable = 0; }
static void dx_dlmsg_log_state(dx_download_msg *dl, int id, const char *tag) {}
static void flush_delayed_work(struct delayed_work *work) { assert(!"unexpected readiness flush"); }

#include "driver-under-test.h"

static void end_io(struct dw_edma **dw)
{
    if (*dw)
        dx_pcie_io_end(*dw);
}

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
    struct dxdev dev = { .type = DX_ACC };
    struct inode inode = { .i_cdev = &dev.cdev };
    struct file file = { .f_inode = &inode };
    struct dxrt_file_ctx *ctx;

    pdev.chip = &chip;
    identity_frees = 0;
    assert(probe_binding(&pdev, &file_binding) == 0);
    binding = file_binding;
    up_events = 0;
    probe_publish(binding);
    assert(binding->published && binding->link_state == DX_LINK_UP);
    assert(dx_pcie_ready(binding) && up_events == 1);
    assert(dxrt_dev_open(&inode, &file) == 0);
    ctx = file.private_data;
    assert(ctx->binding == file_binding && file_binding->lifetime.count == 2);
    dx_dev_unpublish(binding);
    pdev.dev.release(pdev.dev.release_data);
    assert(!identity_frees && dx_pcie_detached(file_binding));
    binding = &replacement;
    dx_dev_publish(binding);
    assert(!dx_pcie_io_begin(0, file_binding));
    assert(dx_pcie_io_begin(0, NULL) == &replacement);
    dx_pcie_io_end(&replacement);
    dx_pcie_put(ctx->binding);
    free(ctx);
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
    assert(notify[0x3c / sizeof(u32)] == 0);
    notify[0x38 / sizeof(u32)] = 0;
    assert(dx_fast_notify(&dw, DX_HIGH_QUEUE, 0) == 0 && notify[0x3c / sizeof(u32)] == 1);
    assert(notify[0x38 / sizeof(u32)] == 0);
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

static void test_queue_protocol(void)
{
    struct pci_dev pdev = endpoint();
    struct dw_edma dw = { .pdev = &pdev, .dev_state = DX_DEV_LIVE, .link_state = DX_LINK_UP };
    dx_download_msg fw = { .ready_flags = DX_DLMSG_READY_RTOS_BOOTED | DX_DLMSG_READY_QUEUE_V2 };
    struct dxdev dev = { .type = DX_ACC, .dl = &fw };
    struct dxrt_file_ctx ctx = { .dx = &dev, .binding = &dw };
    struct mutex lock = {};
    dxrt_queue_t queue = { .enable = 1, .host_lock = &lock };
    dxrt_request_acc_t req = { .req_id = 42 };

    binding = &dw;
    dx_dev_publish(binding);
    assert(dxrt_queue_proto_current() == DXRT_QUEUE_PROTO_V1);
    assert(dxrt_npu_run_requset_acc(&dev, &req, &queue, &lock, DX_NORMAL_QUEUE0) == 0);
    assert(v1_enqueues == 1 && v2_enqueues == 0 && queue_acks == 1);
    assert(lock_doorbells == 1 && request_doorbells == 1);
    assert(dxrt_fast_mmap(&ctx, NULL) == 0);
    assert(dxrt_fast_ioctl(&ctx, 0, 0) == 0);

    /* Model separate loads of the read-only parameter. */
    dxrt_queue_proto_param = DXRT_QUEUE_PROTO_V2;
    dev.fast_ack_due[DX_NORMAL_QUEUE0] = true;
    assert(dxrt_fast_mmap(&ctx, NULL) == -EOPNOTSUPP);
    assert(dxrt_fast_ioctl(&ctx, 0, 0) == -EOPNOTSUPP);
    assert(dxrt_npu_run_requset_acc(&dev, &req, &queue, &lock, DX_NORMAL_QUEUE0) == 0);
    assert(v1_enqueues == 1 && v2_enqueues == 1 && queue_acks == 1);
    assert(lock_doorbells == 1 && request_doorbells == 2);
    assert(dev.fast_ack_due[DX_NORMAL_QUEUE0]);

    dxrt_queue_proto_param = 0;
    assert(dxrt_queue_proto_current() == 0);
    assert(dxrt_fast_mmap(&ctx, NULL) == -EOPNOTSUPP);
    dev.recovery_epoch++;
    fw.ready_flags &= ~DX_DLMSG_READY_QUEUE_V2;
    assert(dxrt_queue_proto_current() == DXRT_QUEUE_PROTO_V2);
    assert(dxrt_npu_run_requset_acc(&dev, &req, &queue, &lock, DX_NORMAL_QUEUE0) == -EOPNOTSUPP);
    assert(v1_enqueues == 1 && v2_enqueues == 1 && dw.io_users == 1);
    binding = NULL;
}

static void finish_readiness_on_unload(struct delayed_work *work)
{
    struct dxdev *dev = container_of(work, struct dxdev, recovery_ready_work);

    dxrt_watch_late_ready(dev, dev->recovery_epoch, true);
}

static void test_readiness_teardown(void)
{
    dx_download_msg fw = {};
    struct dxdev dev = { .dl = &fw, .recovery_epoch = 42 };

    /* Readiness has started, so neither item is pending when unload begins. */
    dev.recovery_ready_work.finish_running = finish_readiness_on_unload;
    dxrt_recovery_state_deinit(&dev);
    assert(dev.late_ready_epoch == dev.recovery_epoch && dev.late_need_drop);
    assert(dev.late_ready_work.disabled && !dev.late_ready_work.pending);
    assert(dev.recovery_ready_work.disabled && !dev.recovery_ready_work.finish_running);
}

static struct dxdev *recovering_dev;

static void detach_during_recovery(void)
{
    dx_dev_unpublish(binding);
    assert(binding->io_users == 1 && !binding->io_drained.done);
}

static void link_event_during_recovery(void)
{
    dxrt_link_event_notify(0, DX_PCIE_LINK_EV_DOWN, recovering_dev);
    dxrt_link_event_notify(0, DX_PCIE_LINK_EV_UP, recovering_dev);
}

static void test_recovery_wait(bool phase_b, bool detach)
{
    struct pci_dev pdev = endpoint();
    struct dw_edma dw = { .pdev = &pdev, .dev_state = DX_DEV_LIVE, .link_state = DX_LINK_UP };
    dx_download_msg fw = { .ready_flags = phase_b ? 0 : DX_DLMSG_READY_MAILBOX_READY };
    dxrt_device_message_t mailbox = {};
    struct dxdev dev = { .type = DX_ACC, .dl = &fw, .msg = &mailbox, .dev_state = DXRT_STATE_READY };
    struct dxrt_file_ctx ctx = { .dx = &dev, .binding = &dw };
    dxrt_message_t cmd = {};
    unsigned long started = jiffies;

    binding = &dw;
    dx_dev_publish(binding);
    assert(dx_pcie_io_begin(0, ctx.binding) == &dw);
    mailbox_reads = 0;
    recovering_dev = &dev;
    after_sleep = detach ? detach_during_recovery : link_event_during_recovery;
    assert(dxrt_recovery_device(&dev, &cmd, &ctx) == -EAGAIN);
    after_sleep = NULL;
    recovering_dev = NULL;
    assert(jiffies - started == 20 && mailbox_reads == (phase_b ? 2U : 1U));
    assert(!dev.recovery_mutex.locked && dev.recovering);
    if (detach) {
        assert(dev.dev_state == DXRT_STATE_RECOVERING && dev.recovery_epoch == 1);
        assert(dw.io_users == 1);
    } else {
        assert(dev.dev_state == DXRT_STATE_TRANSPORT_OK && dev.recovery_epoch == 2);
        assert(dev.recovery_ready_work.pending);
    }
    dx_pcie_io_end(binding);
    assert(dw.io_drained.done == detach);
    binding = NULL;
}

int main(void)
{
    remove_device(true);
    puts("PASS 1 surprise removal wakes DMA and RT without BAR access");
    remove_device(false);
    puts("PASS 2 DMA quiesces before registry purge");
    test_lifetime();
    puts("PASS 3 probe publishes link UP and open retains the detached binding");
    test_runtime_pm();
    puts("PASS 4 runtime PM reference survives until detach and unwinds on failure");
    test_repeat_restore();
    puts("PASS 5 repeat PCI restore and probe snapshot fallback");
    test_bridge_dllla();
    puts("PASS 6 DLLLA comes from a reporting upstream port");
    test_high_queue();
    puts("PASS 7 high queue maps to BAR3 + 0x9e00 and uses its doorbells");
    test_bar_mapping();
    puts("PASS 8 each BAR maps once and probe returns mapping errors");
    test_queue_protocol();
    puts("PASS 9 V2-capable firmware defaults to V1 and V2 rejects fast mmap and ioctl");
    test_readiness_teardown();
    puts("PASS 10 unload prevents running readiness work from queuing the late watch");
    test_recovery_wait(false, true);
    test_recovery_wait(true, true);
    test_recovery_wait(false, false);
    test_recovery_wait(true, false);
    puts("PASS 11 recovery exits both waits on detach or epoch change and preserves newer state");
    return 0;
}
