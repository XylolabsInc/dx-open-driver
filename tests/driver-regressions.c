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

/* Deterministic kernel stubs. The tests drive wakeups and deferred work. */
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int wait_queue_head_t;

#define __iomem
#define BIT(n) (1U << (n))
#define U8_MAX UINT8_MAX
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
#define DX_RECOVERY_REASON_CPU_RESET 3
#define DX_RECOVERY_REASON_FW_UPDATE 4
#define DX_RECOVERY_REASON_FW_UPDATE_NODLMSG 5
#define DX_RECOVERY_STARTED 1
#define DX_RECOVERY_DONE 2
#define DX_RECOVERY_FW_HANG 3
#define MAX_PCIE_CH_NUM 3
#define MAX_DEV_NUM 8
#define NSEC_PER_USEC 1000
#define NSEC_PER_SEC 1000000000ULL
#define MODULE_NAME "dxrt"
#define DX_EVENT_QUEUE_SIZE 2
#define DXRT_MOD_VERSION_NUMBER 1
#define DXRT_RUNTIME_VERSION_SUFFIX "stub"
#define __user
#define __free(name) __attribute__((cleanup(end_io)))
#define DX_DLMSG_READY_MAGIC 0x52454144
#define DX_DLMSG_READY_VERSION 1
#define DX_DLMSG_READY_REQUIRED BIT(3)
#define DXRT_FW_CMD_ACK_WINDOW_MS 2000
#define DXRT_FW_REBOOT_ACK_WINDOW_MS 2000
#define FAST_OPT_SUBMIT BIT(0)
#define ERR_FW_TIMEOUT 300

enum dx_link_state { DX_LINK_UNKNOWN, DX_LINK_UP, DX_LINK_DOWN,
                     DX_LINK_RECOVERING, DX_LINK_DEGRADED };
enum { DX_DEV_LIVE, DX_DEV_AER_RESET, DX_DEV_RECOVERING, DX_DEV_REMOVING };
enum { DX_PCIE_LINK_EV_DOWN, DX_PCIE_LINK_EV_UP, DX_PCIE_LINK_EV_PROBE };
enum { DX_NORMAL_QUEUE0, DX_NORMAL_QUEUE1, DX_NORMAL_QUEUE2, DX_HIGH_QUEUE };
enum { DX_STD, DX_ACC };
typedef enum { DXRT_STATE_READY, DXRT_STATE_RECOVERING,
               DXRT_STATE_TRANSPORT_OK, DXRT_STATE_FW_HANG,
               DXRT_STATE_WAITING_USER, DXRT_STATE_PERM_FAIL } dxrt_dev_state_t;
typedef int dx_pcie_link_event_t;
enum { DXRT_EVENT_ERROR = 1 };
enum { ERR_NONE, NTFY_NONE };
enum { DX_RTOS = 3 };
enum { DXRT_CMD_EVENT, DXRT_CMD_EVENT_V2, DXRT_CMD_SCHEDULE, DX_SCHED_DELETE };
enum { DX_FT_SUB_FULL, DX_FT_SUB_LOCKBELL, DX_FT_SUB_LOCKED };

#define READ_ONCE(x) (x)
#define WRITE_ONCE(x, value) ((x) = (value))
#define smp_load_acquire(p) (*(p))
#define smp_mb() ((void)0)
#define smp_mb__after_atomic() ((void)0)
#define EXPORT_SYMBOL_GPL(name)
#define atomic_read(p) (*(p))
#define atomic_set(p, value) (*(p) = (value))
#define atomic_inc(p) (++*(p))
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
#define pr_err_ratelimited(...) ((void)0)
#define dbg_irq(...) ((void)0)
#define pci_info(pdev, ...) ((void)(pdev))
#define pci_err(pdev, ...) ((void)(pdev))
#define kfree(ptr) mock_free(ptr)
#define kzalloc(size, flags) calloc(1, size)

static void (*on_cmpxchg)(int *);

static int atomic_cmpxchg(int *p, int old, int value)
{
    int previous;

    if (on_cmpxchg) {
        void (*hook)(int *) = on_cmpxchg;

        on_cmpxchg = NULL;
        hook(p);
    }
    previous = *p;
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
struct work_struct { int unused; };
struct delayed_work { struct work_struct work; };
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
    int health_work, recovery_work;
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

typedef struct {
    u32 enable, irq_done, flag, access, elem_size, max_count;
    u32 buffer[32];
} dxrt_queue_t;
typedef struct { u32 size; int cmd, sub_cmd; void *data; } dxrt_message_t;
typedef struct { u32 data[8]; } dxrt_device_message_t;
typedef struct { u32 unused; } dxrt_request_acc_t;
typedef struct {
    u32 ready_magic, ready_flags;
    u16 ready_version;
    u8 bt_step;
} dx_download_msg;
struct dx_fast_state { int epoch; u32 geom_gen, geom_ok, capacity[3]; };
struct inode { int minor; int *i_cdev; };
struct file { struct inode *f_inode; void *private_data; };
struct dxrt_file_ctx {
    struct dw_edma *binding;
    struct dxdev *dx;
    struct dx_fast_state *fast;
    int terminating, owner_tgid, fast_gate;
};
struct dxdev {
    int cdev, open_files, error, notify, error_lock;
    struct { int req_id; } response;
    struct { int irq_event; } *npu;
    int id, type, dev_state, recovering, last_recovery_reason, recovery_epoch;
    int response_pending[MAX_PCIE_CH_NUM + 1], sched_gen;
    int recovery_count, recovery_fail_count;
    u64 last_recovery_jiffies;
    struct delayed_work recovery_ready_work;
    struct mutex recovery_mutex, request_queue_mutex, request_queue1_mutex;
    struct mutex request_queue2_mutex, request_high_queue_mutex, msg_lock;
    void *msg;
    dx_download_msg *dl;
    dxrt_queue_t *request_queue, *request_queue1, *request_queue2, *request_high_queue;
    bool fast_ack_due[3];
    wait_queue_head_t response_wq[MAX_PCIE_CH_NUM + 1], event_wq;
};

static struct dw_edma *binding;
static struct dw_edma_info *waiter;
static struct dxdev *link_client;
static int identity_frees, down_events, up_events, probe_events, engine_stops, dma_removes;
static int registry_purges, health_delay, reinit_result, endpoint_reset_result;
static int stale_responses, firmware_reboots, readiness_probes, quiesced, scheduler_clears;
static int readiness_delay, ping_result, fw_timeout_events, device_inits;
static bool use_sbr, notify_up_during_reset, init_completed;
static void (*on_wait)(void);
static void (*on_wait_return)(wait_queue_head_t *);
static void (*on_wake)(wait_queue_head_t *);
static void (*on_sleep)(unsigned int);
static void (*on_reboot_command)(void);
static void (*on_channel_status)(void);
static void (*before_unlock)(struct mutex *);
static wait_queue_head_t *expected_wait_queue;
static unsigned long jiffies;
static u64 clock_step = 1;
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
static void mutex_unlock(struct mutex *lock)
{
    assert(lock->locked);
    if (before_unlock)
        before_unlock(lock);
    lock->locked = false;
}
static bool mutex_is_locked(struct mutex *lock) { return lock->locked; }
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

static void wake_up(wait_queue_head_t *wq)
{
    (*wq)++;
    if (on_wake)
        on_wake(wq);
}
#define wake_up_interruptible(wq) wake_up(wq)
void dxrt_link_event_notify(u32 id, dx_pcie_link_event_t event, void *data);
static void dx_pcie_notify_link_event(int id, int event)
{
    if (event == DX_PCIE_LINK_EV_DOWN)
        down_events++;
    else if (event == DX_PCIE_LINK_EV_PROBE)
        probe_events++;
    else {
        assert(event == DX_PCIE_LINK_EV_UP);
        up_events++;
    }
    if (link_client)
        dxrt_link_event_notify(id, event, link_client);
}
static void dx_pcie_send_stable_check(int id) {}
static void dx_pcie_set_init_completed(int id) { init_completed = true; }
static bool dx_pcie_test_and_clear_init_completed(int id)
{
    bool old = init_completed;

    init_completed = false;
    return old;
}
static void dxrt_device_init(struct dxdev *dev) { device_inits++; }
static int down_read_trylock(int *gate) { return 1; }
static void up_read(int *gate) {}
static bool dxrt_fast_busy(struct dxrt_file_ctx *ctx) { return false; }
static void flush_workqueue(void *wq) {}
#define system_freezable_power_efficient_wq NULL
#define cancel_delayed_work_sync(work) ((void)(work))
#define cancel_work_sync(work) ((void)(work))
#define cancel_delayed_work(work) ((void)(work))
#define queue_delayed_work(wq, work, delay) (health_delay = (delay))
#define mod_delayed_work(wq, work, delay) (readiness_delay = (delay), readiness_probes++)
#define msecs_to_jiffies(ms) ((unsigned long)(ms))
#define time_before(a, b) ((a) < (b))
#define time_after(a, b) ((a) > (b))
#define time_after_eq(a, b) ((a) >= (b))
static void msleep(unsigned int ms)
{
    jiffies += ms;
    if (on_sleep)
        on_sleep(ms);
}
static int msleep_interruptible(unsigned int ms) { msleep(ms); return 0; }
static u64 ktime_get_ns(void) { jiffies += clock_step; return jiffies; }
#define fatal_signal_pending(task) false
#define need_resched() false
#define cpu_relax() ((void)0)
#define udelay(usecs) ((void)(usecs))
#define min(a, b) ((a) < (b) ? (a) : (b))
#define wait_event_timeout(wq, condition, wait) ((condition) ? (long)(wait) : (msleep(wait), 0L))
#define wait_event_interruptible_timeout(wq, condition, wait) wait_event_timeout(wq, condition, wait)

static void deliver_wait_hook(wait_queue_head_t *wq)
{
    void (*hook)(void) = on_wait;

    assert(hook);
    assert(!expected_wait_queue || expected_wait_queue == wq);
    on_wait = NULL;
    hook();
}

static int finish_wait(wait_queue_head_t *wq)
{
    if (on_wait_return)
        on_wait_return(wq);
    return 0;
}

#define wait_event_interruptible(wq, condition) \
    ((condition) ? finish_wait(&(wq)) : \
     (deliver_wait_hook(&(wq)), assert(condition), finish_wait(&(wq))))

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
    else
        quiesced++;
}
static struct dw_edma_chan *dchan2dw_edma_chan(struct dma_chan *chan) { return chan->channel; }
static unsigned int timeout = 500;
static int dw_edma_v0_core_edma_restore(struct dw_edma *dw) { return reinit_result; }

static int dmaengine_terminate_all(struct dma_chan *chan) { return 0; }
static int dw_edma_v0_core_ch_status_checked(struct dw_edma_chan *chan, u32 *status)
{
    if (on_channel_status) {
        void (*hook)(void) = on_channel_status;

        on_channel_status = NULL;
        hook();
    }
    if (chan->hw_status == U32_MAX)
        return -ENODEV;
    *status = chan->hw_status;
    return 0;
}
static int dx_edma_select_reset_method(struct pci_dev *pdev, bool *sbr)
{
    *sbr = use_sbr;
    return 0;
}
static void dx_edma_save_msi_before_reset(struct dw_edma *dw, struct msi_msg *msi) {}
static void dx_edma_do_sbr(struct pci_dev *pdev, struct pci_dev *bridge) {}
static int pcie_flr(struct pci_dev *pdev) { return 0; }
static bool dx_edma_sbr_viable(struct pci_dev *pdev) { return true; }
static int dx_edma_restore_msi_after_reset(struct dw_edma *dw, struct msi_msg *msi)
{
    if (notify_up_during_reset)
        dx_pcie_notify_link_event(dw->idx, DX_PCIE_LINK_EV_UP);
    return endpoint_reset_result;
}
static void edma_reprogram_hw(struct dw_edma *dw) {}
static void dx_edma_pcie_reset_diag(struct dw_edma *dw, struct pci_dev *pdev) {}
static bool dx_edma_flr_channels_stuck(struct dw_edma *dw) { return false; }
struct list_head { int unused; };
#define LIST_HEAD(name) struct list_head name = {}
static bool list_empty(struct list_head *list) { return true; }
static void vchan_synchronize(struct virt_dma_chan *chan) {}
static void vchan_get_all_descriptors(struct virt_dma_chan *chan, struct list_head *list) {}
static void vchan_dma_desc_free_list(struct virt_dma_chan *chan, struct list_head *list) {}

static void writel(u32 value, void *addr) { *(u32 *)addr = value; writes++; }
static u32 readl(const u32 *addr) { return *addr; }
#define dx_read8(base, type, member) ((base)->member)
#define dx_read32(base, type, member) ((base)->member)
#define DX_FIELD_ADDR(base, type, member) (&(base)->member)
static u16 readw(const u16 *addr) { return *addr; }
static void clear_queue_list(struct dxdev *dev) { scheduler_clears++; }
static void dx_pcie_clear_response_queue(int id) { stale_responses = 0; }
static void emit_recovery_event(struct dxdev *dev, int event, int reason) {}
static void dx_pcie_get_driver_info(struct deepx_pcie_info *info, int id)
{
    *info = (struct deepx_pcie_info) {};
}
static int copy_to_user(void *to, const void *from, size_t size)
{
    memcpy(to, from, size);
    return 0;
}
static ssize_t strscpy(char *to, const char *from, size_t size)
{
    return snprintf(to, size, "%s", from);
}
static void dxrt_disable_queue(dxrt_queue_t *q) { writel(0, &q->enable); }
static void dxrt_enable_queue(dxrt_queue_t *q) { writel(1, &q->enable); }
static int dxrt_is_queue_full(dxrt_queue_t *q) { return 0; }
static void dxrt_lock_queue(dxrt_queue_t *q) { q->access = 1; }
static void dx_ft_stamp(int id, int event) {}
static void dx_pcie_enqueue_event_response(int id, int reason)
{
    assert(reason == ERR_FW_TIMEOUT);
    fw_timeout_events++;
}

#define DXRT_MSG_DATA_ADDR(dev) ((dev)->msg)
#define to_delayed_work(ptr) container_of(ptr, struct delayed_work, work)
#define reason_str(reason) "recovery"
static unsigned int dxrt_dlmsg_ready_timeout_ms = 60, dxrt_ping_timeout_ms = 20;
static int dxrt_copy_from_user_io(int num, void *to, void *from, int size) { return 0; }
static void dxrt_msg_to_dev(struct dxdev *dev, dxrt_message_t *msg) {}
static void dx_pcie_notify_msg_to_device(int id)
{
    firmware_reboots++;
    if (on_reboot_command)
        on_reboot_command();
}
static int fw_ping_probe(struct dxdev *dev, unsigned int ms, int epoch) { return ping_result; }
static int dxrt_wait_fw_reboot_legacy_settle(struct dxdev *dev, int epoch, const char *tag) { return 0; }
static void fw_send_stable_check(struct dxdev *dev) {}
static bool perm_fail_check(struct dxdev *dev) { return false; }
static void dxrt_recovery_ready_work_fn(struct work_struct *work);
static void flush_delayed_work(struct delayed_work *work) { dxrt_recovery_ready_work_fn(&work->work); }
static int dxrt_handle_event(struct dxdev *dev, dxrt_message_t *msg, struct dxrt_file_ctx *ctx);
static int dxrt_handle_event_v2(struct dxdev *dev, dxrt_message_t *msg, struct dxrt_file_ctx *ctx);
static int message_handler_general(struct dxdev *dev, dxrt_message_t *msg, struct dxrt_file_ctx *ctx)
{
    if (msg->cmd == DXRT_CMD_EVENT)
        return dxrt_handle_event(dev, msg, ctx);
    assert(msg->cmd == DXRT_CMD_EVENT_V2);
    return dxrt_handle_event_v2(dev, msg, ctx);
}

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
    probe_events = 0;
    probe_publish(binding);
    assert(binding->published && dx_pcie_ready(binding) && probe_events == 1);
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

static void test_failed_reinit(void)
{
    struct pci_dev pdev = endpoint();
    struct dw_edma dw = { .pdev = &pdev, .dev_state = DX_DEV_LIVE, .link_state = DX_LINK_UP,
                          .background_recovery_paused = 1, .link_health_enabled = 1 };
    struct dw_edma_chip chip = { .dw = &dw };
    pdev.chip = &chip;
    up_events = 0;
    reinit_result = -EIO;
    dx_dma_pcie_reset_done(&pdev);
    assert(dw.link_state == DX_LINK_DOWN && !up_events && health_delay == 0);
    assert(!dx_pcie_ready(&dw) && !dw.background_recovery_paused);
    reinit_result = 0;
    assert(dx_dma_full_reinit(&dw) == 0 && dx_pcie_ready(&dw) && up_events == 1);
}

struct recovery_fixture {
    struct pci_dev pdev;
    struct dw_edma dw;
    struct dw_edma_chip chip;
    struct dw_edma_chan channels[2];
    struct dx_edma_irq irq;
    struct dx_pcie_msg mailbox;
    struct dxrt_file_ctx ctx;
    struct dx_fast_state fast;
    struct dxdev dev;
    dxrt_queue_t queue;
    dxrt_message_t msg;
    dx_download_msg dl;
    u32 doorbells[0x40 / sizeof(u32)];
};

static void ready_mailbox(struct recovery_fixture *fixture)
{
    fixture->dl = (dx_download_msg) {
        .bt_step = DX_RTOS, .ready_magic = DX_DLMSG_READY_MAGIC,
        .ready_version = DX_DLMSG_READY_VERSION, .ready_flags = DX_DLMSG_READY_REQUIRED,
    };
    fixture->dev.dl = &fixture->dl;
    fixture->dev.msg = &fixture->msg;
}

static void finish_firmware_boot(unsigned int ms)
{
    assert(ms == 20);
    link_client->dl->bt_step = DX_RTOS;
    link_client->dl->ready_flags = DX_DLMSG_READY_REQUIRED;
    on_sleep = NULL;
}

static void firmware_reboots_in_stub(void)
{
    link_client->dl->ready_flags = 0;
    on_sleep = finish_firmware_boot;
}

static void init_recovery(struct recovery_fixture *fixture, bool health)
{
    *fixture = (struct recovery_fixture) {};
    fixture->pdev = endpoint();
    fixture->pdev.chip = &fixture->chip;
    fixture->chip.dw = &fixture->dw;
    fixture->dw = (struct dw_edma) {
        .pdev = &fixture->pdev, .dev_state = DX_DEV_LIVE, .link_state = DX_LINK_UP,
        .link_health_enabled = health, .ref_count = 1, .wr_ch_cnt = 2,
        .chan = fixture->channels, .dx_msg = &fixture->mailbox,
        .nr_irqs = 1, .irq = &fixture->irq,
    };
    fixture->dev = (struct dxdev) {
        .type = DX_ACC, .dev_state = DXRT_STATE_FW_HANG,
        .last_recovery_reason = DX_RECOVERY_REASON_FW_TIMEOUT,
        .request_high_queue = &fixture->queue,
    };
    ready_mailbox(fixture);
    fixture->ctx = (struct dxrt_file_ctx) { .binding = &fixture->dw, .dx = &fixture->dev };
    fixture->mailbox.notify = fixture->doorbells;
    binding = &fixture->dw;
    binding->dx_ver = 3;
    dx_dev_publish(binding);
    link_client = &fixture->dev;
    stale_responses = firmware_reboots = readiness_probes = quiesced = 0;
    down_events = up_events = probe_events = scheduler_clears = 0;
    endpoint_reset_result = fw_timeout_events = ping_result = device_inits = 0;
    use_sbr = notify_up_during_reset = init_completed = false;
    on_wait = on_channel_status = NULL;
    on_sleep = NULL;
    on_reboot_command = firmware_reboots_in_stub;
    on_wait_return = on_wake = NULL;
    expected_wait_queue = NULL;
    writes = 0;
}

static int recover(struct recovery_fixture *fixture)
{
    struct dw_edma *dw = dx_pcie_io_begin(fixture->dev.id, &fixture->dw);
    int ret;

    assert(dw == &fixture->dw);
    ret = dxrt_recovery_device(&fixture->dev, &fixture->msg, &fixture->ctx);
    dx_pcie_io_end(dw);
    return ret;
}

static void finish_recovery(void)
{
    binding = NULL;
    link_client = NULL;
}

static void test_manual_recovery(bool health)
{
    struct recovery_fixture fixture;
    struct dxdev *dev = &fixture.dev;

    init_recovery(&fixture, health);
    fixture.channels[0].hw_status = 2;
    fixture.mailbox.event_queue.count = 1;
    stale_responses = 1;
    for (int i = 0; i <= MAX_PCIE_CH_NUM; i++)
        dev->response_pending[i] = 1;
    endpoint_reset_result = -EIO;

    assert(recover(&fixture) == -EIO);
    assert(!stale_responses && !fixture.mailbox.event_queue.count);
    for (int i = 0; i <= MAX_PCIE_CH_NUM; i++) {
        assert(!dev->response_pending[i]);
        assert(dev->response_wq[i] == 3);
    }
    assert(dev->event_wq == 2 && fixture.irq.user_irqs[0].events_wq == 1);
    assert(dev->dev_state == DXRT_STATE_WAITING_USER && !dev->recovering);
    assert(dxrt_dev_state_errno(dev) == -EIO && !writes && !firmware_reboots);

    if (health) {
        assert(fixture.dw.dev_state == DX_DEV_AER_RESET &&
               fixture.dw.link_state == DX_LINK_DOWN && !dx_pcie_ready(&fixture.dw));
        assert(!down_events && dx_dma_full_reinit(&fixture.dw) == 0 && up_events == 1);
        assert(dev->dev_state == DXRT_STATE_WAITING_USER && !dev->recovering);
        assert(!readiness_probes && !firmware_reboots);
    } else {
        assert(fixture.dw.dev_state == DX_DEV_LIVE && fixture.dw.link_state == DX_LINK_UP);
        assert(!up_events);
    }

    assert(dx_pcie_ready(&fixture.dw));
    assert(dx_sgdma_init(fixture.dw.idx) == 0);
    endpoint_reset_result = 0;
    fixture.channels[0].hw_status = 3;
    assert(recover(&fixture) == 0);
    assert(dev->dev_state == DXRT_STATE_READY && !dev->recovering);
    assert(firmware_reboots == 1 && writes == 2 && fixture.queue.enable == 1);
    finish_recovery();
}

static struct recovery_fixture *waiting_fixture;

static void deliver_error_event(void)
{
    struct dx_pcie_msg *mailbox = &waiting_fixture->mailbox;

    mailbox->event_queue.count = 1;
    mailbox->event_queue.entries[0].event_type = DXRT_EVENT_ERROR;
    mailbox->event_queue.entries[0].dx_rt_err.err_code = ERR_FW_TIMEOUT;
    dx_pcie_interrupt_event_wakeup(0);
    wake_up_interruptible(&waiting_fixture->dev.event_wq);
}

static void test_fenced_events_sleep(void)
{
    const int commands[] = { DXRT_CMD_EVENT, DXRT_CMD_EVENT_V2 };

    for (size_t i = 0; i < sizeof(commands) / sizeof(commands[0]); i++) {
        struct recovery_fixture fixture;
        dx_pcie_dev_event_t event = {};

        init_recovery(&fixture, true);
        fixture.dev.dev_state = DXRT_STATE_WAITING_USER;
        fixture.dw.link_state = DX_LINK_DOWN;
        fixture.msg.cmd = commands[i];
        fixture.msg.data = &event;
        init_completed = true;
        waiting_fixture = &fixture;
        expected_wait_queue = i ? &fixture.dev.event_wq : &fixture.irq.user_irqs[0].events_wq;
        on_wait = deliver_error_event;
        assert(dxrt_dev_message(&fixture.ctx, &fixture.msg) == 0);
        assert(!on_wait && event.dx_rt_err.err_code == ERR_FW_TIMEOUT);
        assert(!device_inits && init_completed);
        finish_recovery();
    }
}

static void test_down_cleans_up_in_every_state(void)
{
    for (int state = DXRT_STATE_READY; state <= DXRT_STATE_PERM_FAIL; state++) {
        struct recovery_fixture fixture;
        bool fenced = state == DXRT_STATE_FW_HANG || state == DXRT_STATE_WAITING_USER ||
                      state == DXRT_STATE_PERM_FAIL;

        init_recovery(&fixture, true);
        fixture.dev.dev_state = state;
        fixture.dev.recovery_epoch = 7;
        stale_responses = fixture.mailbox.event_queue.count = 1;
        fixture.irq.user_irqs[0].events_irq = 1;
        for (int i = 0; i <= MAX_PCIE_CH_NUM; i++)
            fixture.dev.response_pending[i] = 1;

        dx_dma_quiesce_for_link_down(&fixture.dw);
        assert(fixture.dev.dev_state == (fenced ? state : DXRT_STATE_RECOVERING));
        assert(fixture.dev.recovery_epoch == 8 && scheduler_clears == 1);
        assert(!stale_responses && !fixture.mailbox.event_queue.count);
        assert(fixture.dev.event_wq && fixture.irq.user_irqs[0].events_wq);
        for (int i = 0; i <= MAX_PCIE_CH_NUM; i++) {
            assert(!fixture.dev.response_pending[i]);
            assert(fixture.dev.response_wq[i]);
        }
        finish_recovery();
    }
}

static void race_link_down_state(int *state)
{
    assert(*state == DXRT_STATE_READY);
    *state = DXRT_STATE_TRANSPORT_OK;
}

static void test_down_retries_state_change(void)
{
    struct recovery_fixture fixture;

    init_recovery(&fixture, true);
    fixture.dev.dev_state = DXRT_STATE_READY;
    on_cmpxchg = race_link_down_state;
    dx_dma_quiesce_for_link_down(&fixture.dw);
    assert(fixture.dev.dev_state == DXRT_STATE_RECOVERING && fixture.dev.recovering);
    assert(fixture.dev.recovery_epoch == 1 && fixture.dev.event_wq);
    assert(!on_cmpxchg);
    finish_recovery();
}

static void detach_with_io_user(void)
{
    struct recovery_fixture *fixture = waiting_fixture;

    dx_dev_unpublish(&fixture->dw);
    assert(!fixture->dw.io_drained.done);
    dx_dma_quiesce_for_link_down(&fixture->dw);
}

static void detach_from_event_wait(void)
{
    detach_with_io_user();
    /* Another waiter can consume the shared IRQ flag before we run. */
    waiting_fixture->irq.user_irqs[0].events_irq = 0;
}

static void test_remove_drains_event_waiters(void)
{
    const int commands[] = { DXRT_CMD_EVENT, DXRT_CMD_EVENT_V2 };
    const int states[] = { DXRT_STATE_FW_HANG, DXRT_STATE_WAITING_USER, DXRT_STATE_PERM_FAIL };

    for (size_t i = 0; i < sizeof(commands) / sizeof(commands[0]); i++) {
        for (size_t j = 0; j < sizeof(states) / sizeof(states[0]); j++) {
            struct recovery_fixture fixture;

            init_recovery(&fixture, true);
            fixture.dev.dev_state = states[j];
            fixture.msg.cmd = commands[i];
            waiting_fixture = &fixture;
            expected_wait_queue = i ? &fixture.dev.event_wq : &fixture.irq.user_irqs[0].events_wq;
            on_wait = detach_from_event_wait;
            assert(dxrt_dev_message(&fixture.ctx, &fixture.msg) == -ECANCELED);
            assert(!on_wait && fixture.dw.io_drained.done);
            assert(fixture.dev.event_wq && fixture.irq.user_irqs[0].events_wq);
            assert(dxrt_dev_message(&fixture.ctx, &fixture.msg) == -ECANCELED);
            finish_recovery();
        }
    }
}

static void race_event_dequeue(wait_queue_head_t *wq)
{
    assert(wq == &waiting_fixture->dev.event_wq);
    on_wait_return = NULL;
    waiting_fixture->mailbox.event_queue.count = 0;
}

static void test_v2_empty_queue_race(void)
{
    struct recovery_fixture fixture;

    init_recovery(&fixture, true);
    fixture.msg.cmd = DXRT_CMD_EVENT_V2;
    fixture.mailbox.event_queue.count = 1;
    waiting_fixture = &fixture;
    expected_wait_queue = &fixture.dev.event_wq;
    on_wait_return = race_event_dequeue;
    on_wait = detach_from_event_wait;
    assert(dxrt_dev_message(&fixture.ctx, &fixture.msg) == -ECANCELED);
    assert(fixture.dw.io_drained.done && !on_wait && !on_wait_return);
    finish_recovery();
}

static void test_fast_link_loss(void)
{
    for (int owed_ack = 0; owed_ack <= 1; owed_ack++) {
        struct recovery_fixture fixture;
        struct dw_edma replacement;

        init_recovery(&fixture, true);
        fixture.dev.dev_state = DXRT_STATE_READY;
        fixture.ctx.fast = &fixture.fast;
        fixture.dev.fast_ack_due[0] = owed_ack;
        fixture.queue.irq_done = fixture.queue.flag = U32_MAX;

        assert(fast_lock(&fixture.ctx, &fixture.queue, 0, 0) == -ENODEV);
        assert(fixture.dev.dev_state == DXRT_STATE_READY && !fw_timeout_events);
        if (owed_ack) {
            replacement = fixture.dw;
            dx_dev_unpublish(&fixture.dw);
            dx_dma_quiesce_for_link_down(&fixture.dw);
            assert(fixture.dw.io_drained.done);
            binding = &replacement;
            probe_publish(binding);
            assert(!dx_pcie_io_begin(0, &fixture.dw));
        } else {
            dx_dma_quiesce_for_link_down(&fixture.dw);
            assert(dx_dma_full_reinit(&fixture.dw) == 0);
        }
        assert(fixture.dev.dev_state == DXRT_STATE_TRANSPORT_OK && readiness_probes == 1);
        flush_delayed_work(&fixture.dev.recovery_ready_work);
        assert(fixture.dev.dev_state == DXRT_STATE_READY && !firmware_reboots);
        finish_recovery();
    }
}

static void test_firmware_hang_survives_link_repair(void)
{
    struct recovery_fixture fixture;

    init_recovery(&fixture, true);
    fixture.dev.dev_state = DXRT_STATE_READY;
    fixture.ctx.fast = &fixture.fast;
    clock_step = NSEC_PER_SEC;
    assert(fast_lock(&fixture.ctx, &fixture.queue, 0, 0) == -ETIMEDOUT);
    clock_step = 1;
    assert(fixture.dev.dev_state == DXRT_STATE_FW_HANG && fw_timeout_events == 1);
    dx_dma_quiesce_for_link_down(&fixture.dw);
    assert(dx_dma_full_reinit(&fixture.dw) == 0);
    assert(fixture.dev.dev_state == DXRT_STATE_FW_HANG && !readiness_probes);
    finish_recovery();
}

static void test_fenced_manual_recovery_refuses_handoff(void)
{
    const int fences[] = { DXRT_STATE_FW_HANG, DXRT_STATE_WAITING_USER, DXRT_STATE_PERM_FAIL };

    for (size_t i = 0; i < sizeof(fences) / sizeof(fences[0]); i++) {
        struct recovery_fixture fixture;
        int expected = fences[i] == DXRT_STATE_PERM_FAIL ? fences[i] : DXRT_STATE_WAITING_USER;

        init_recovery(&fixture, true);
        fixture.dev.dev_state = fences[i];
        fixture.dw.dev_state = DX_DEV_AER_RESET;
        fixture.dw.link_state = DX_LINK_DOWN;
        assert(recover(&fixture) == -EAGAIN);
        assert(fixture.dev.dev_state == expected && !fixture.dev.recovering);
        assert(dx_dma_full_reinit(&fixture.dw) == 0);
        assert(fixture.dev.dev_state == expected && !readiness_probes && !firmware_reboots);
        fixture.channels[0].hw_status = fixture.channels[1].hw_status = 3;
        assert(recover(&fixture) == 0);
        assert(fixture.dev.dev_state == DXRT_STATE_READY && firmware_reboots == 1);
        finish_recovery();
    }
}

static void test_detach_during_manual_recovery(void)
{
    const int states[] = { DXRT_STATE_READY, DXRT_STATE_FW_HANG, DXRT_STATE_PERM_FAIL };

    for (size_t i = 0; i < sizeof(states) / sizeof(states[0]); i++) {
        struct recovery_fixture fixture;
        int expected = states[i] == DXRT_STATE_PERM_FAIL ? states[i] : DXRT_STATE_WAITING_USER;

        init_recovery(&fixture, true);
        fixture.dev.dev_state = states[i];
        fixture.channels[0].hw_status = fixture.channels[1].hw_status = 3;
        waiting_fixture = &fixture;
        on_channel_status = detach_with_io_user;
        assert(recover(&fixture) == -ENODEV);
        assert(fixture.dev.dev_state == expected && !fixture.dev.recovering);
        assert(fixture.dw.io_drained.done && !firmware_reboots && !writes);
        finish_recovery();
    }
}

static void test_new_binding_uses_v011_probe_rules(void)
{
    const int states[] = { DXRT_STATE_READY, DXRT_STATE_FW_HANG, DXRT_STATE_PERM_FAIL };

    for (size_t i = 0; i < sizeof(states) / sizeof(states[0]); i++) {
        struct recovery_fixture fixture;
        struct dw_edma replacement;

        init_recovery(&fixture, true);
        fixture.dev.dev_state = states[i];
        replacement = fixture.dw;
        dx_dev_unpublish(&fixture.dw);
        dx_dma_quiesce_for_link_down(&fixture.dw);
        binding = &replacement;
        probe_publish(binding);
        assert(probe_events == 1 && !dx_pcie_io_begin(0, &fixture.dw));
        if (states[i] == DXRT_STATE_PERM_FAIL) {
            assert(fixture.dev.dev_state == DXRT_STATE_PERM_FAIL && !readiness_probes);
        } else {
            assert(fixture.dev.dev_state == DXRT_STATE_TRANSPORT_OK && readiness_probes == 1);
            flush_delayed_work(&fixture.dev.recovery_ready_work);
            assert(fixture.dev.dev_state == DXRT_STATE_READY && !firmware_reboots);
        }
        finish_recovery();
    }
}

static void restore_link_before_unlock(struct mutex *lock)
{
    if (lock != &waiting_fixture->dev.recovery_mutex)
        return;
    before_unlock = NULL;
    assert(dx_dma_full_reinit(&waiting_fixture->dw) == 0);
    assert(up_events == 1 && !readiness_probes);
}

static void test_handoff_rechecks_link_up(void)
{
    struct recovery_fixture fixture;

    init_recovery(&fixture, true);
    fixture.dev.dev_state = DXRT_STATE_READY;
    fixture.dw.dev_state = DX_DEV_AER_RESET;
    fixture.dw.link_state = DX_LINK_DOWN;
    waiting_fixture = &fixture;
    before_unlock = restore_link_before_unlock;
    assert(recover(&fixture) == -EAGAIN);
    assert(!before_unlock && !firmware_reboots);
    assert(fixture.dev.dev_state == DXRT_STATE_TRANSPORT_OK && readiness_probes == 1);
    finish_recovery();
}

static void check_failure_state_at_wake(wait_queue_head_t *wq)
{
    assert(waiting_fixture->dev.dev_state == DXRT_STATE_WAITING_USER);
}

static void test_failed_reset_publishes_state_before_wake(void)
{
    struct recovery_fixture fixture;

    init_recovery(&fixture, true);
    fixture.channels[0].hw_status = 2;
    endpoint_reset_result = -EIO;
    waiting_fixture = &fixture;
    on_wake = check_failure_state_at_wake;
    assert(recover(&fixture) == -EIO);
    assert(fixture.dev.event_wq && fixture.irq.user_irqs[0].events_wq);
    on_wake = NULL;
    finish_recovery();
}

static void test_reboot_timeout_wakes_legacy_event(void)
{
    struct recovery_fixture fixture;

    init_recovery(&fixture, true);
    on_reboot_command = NULL;
    fixture.channels[0].hw_status = fixture.channels[1].hw_status = 3;
    assert(recover(&fixture) == -ETIMEDOUT);
    assert(firmware_reboots == 1 && !readiness_probes);
    assert(fixture.dev.dev_state == DXRT_STATE_WAITING_USER && !fixture.dev.recovering);
    assert(fixture.irq.user_irqs[0].events_wq == 1 && fixture.dev.event_wq >= 2);
    finish_recovery();
}

static void link_glitch_during_reboot_command(void)
{
    link_client->dl->bt_step = U8_MAX;
    on_sleep = finish_firmware_boot;
}

static void test_reboot_requires_readable_drop(void)
{
    struct recovery_fixture fixture;

    init_recovery(&fixture, true);
    fixture.channels[0].hw_status = fixture.channels[1].hw_status = 3;
    fixture.dl.ready_flags = 0;
    assert(recover(&fixture) == -EAGAIN && !firmware_reboots);

    ready_mailbox(&fixture);
    on_reboot_command = link_glitch_during_reboot_command;
    assert(recover(&fixture) == -ETIMEDOUT);
    assert(fixture.dev.dev_state == DXRT_STATE_WAITING_USER && !readiness_probes);

    on_reboot_command = firmware_reboots_in_stub;
    assert(recover(&fixture) == 0);
    assert(fixture.dev.dev_state == DXRT_STATE_READY && readiness_probes == 1);
    finish_recovery();
}

static void test_probe_retries_after_unreadable_link(void)
{
    struct recovery_fixture fixture;

    init_recovery(&fixture, true);
    ready_mailbox(&fixture);
    fixture.dev.dev_state = DXRT_STATE_TRANSPORT_OK;
    fixture.dev.recovering = 1;
    fixture.dev.last_recovery_reason = DX_RECOVERY_REASON_LINK_FLAP;

    fixture.dl.ready_flags = U32_MAX;
    flush_delayed_work(&fixture.dev.recovery_ready_work);
    assert(fixture.dev.dev_state == DXRT_STATE_TRANSPORT_OK && !fixture.dev.recovery_fail_count);
    assert(readiness_probes == 1 && readiness_delay > 0);

    ready_mailbox(&fixture);
    ping_result = -ENODEV;
    flush_delayed_work(&fixture.dev.recovery_ready_work);
    assert(fixture.dev.dev_state == DXRT_STATE_TRANSPORT_OK && !fixture.dev.recovery_fail_count);
    assert(readiness_probes == 2);

    ping_result = 0;
    flush_delayed_work(&fixture.dev.recovery_ready_work);
    assert(fixture.dev.dev_state == DXRT_STATE_READY && !firmware_reboots);
    finish_recovery();
}

static void test_link_events_during_manual_recovery(void)
{
    struct recovery_fixture fixture;

    init_recovery(&fixture, true);
    fixture.channels[0].hw_status = 2;
    endpoint_reset_result = -EIO;
    notify_up_during_reset = true;
    assert(recover(&fixture) == -EIO && up_events == 1);
    assert(!readiness_probes);
    assert(fixture.dev.dev_state == DXRT_STATE_WAITING_USER);
    dx_pcie_notify_link_event(0, DX_PCIE_LINK_EV_DOWN);
    assert(fixture.dev.dev_state == DXRT_STATE_WAITING_USER && !fixture.dev.recovering);
    assert(dx_dma_full_reinit(&fixture.dw) == 0 && up_events == 2);
    assert(!readiness_probes && fixture.dev.dev_state == DXRT_STATE_WAITING_USER);
    finish_recovery();
}

static void test_link_owned_recovery(void)
{
    struct recovery_fixture fixture;

    init_recovery(&fixture, true);
    fixture.dev.dev_state = DXRT_STATE_READY;
    fixture.dw.dev_state = DX_DEV_AER_RESET;
    fixture.dw.link_state = DX_LINK_DOWN;
    /* DMA can publish its fence before the RT link-down callback runs. */
    assert(recover(&fixture) == -EAGAIN);
    assert(fixture.dev.dev_state == DXRT_STATE_RECOVERING && fixture.dev.recovering);
    assert(!writes && !firmware_reboots);
    dx_pcie_notify_link_event(0, DX_PCIE_LINK_EV_DOWN);
    assert(dx_dma_full_reinit(&fixture.dw) == 0);
    assert(fixture.dev.dev_state == DXRT_STATE_TRANSPORT_OK && readiness_probes == 1);
    finish_recovery();
}

static void test_unread_channels(void)
{
    struct recovery_fixture fixture;

    init_recovery(&fixture, true);
    fixture.channels[0].hw_status = U32_MAX;
    fixture.channels[1].hw_status = 3;
    assert(recover(&fixture) == 0);
    assert(dx_pcie_ready(&fixture.dw) && firmware_reboots == 1 && !quiesced);

    fixture.dw.ref_count = 0;
    assert(recover(&fixture) == 0 && firmware_reboots == 2 && !quiesced);

    fixture.channels[1].hw_status = U32_MAX;
    writes = 0;
    assert(recover(&fixture) == -EIO);
    assert(fixture.dw.link_state == DX_LINK_DOWN && !dx_pcie_ready(&fixture.dw));
    assert(fixture.dev.dev_state == DXRT_STATE_WAITING_USER && !fixture.dev.recovering);
    assert(!writes && firmware_reboots == 2 && !quiesced);
    finish_recovery();
}

static void test_endpoint_reset_type(void)
{
    struct recovery_fixture fixture;

    init_recovery(&fixture, true);
    fixture.channels[0].hw_status = 2;
    assert(recover(&fixture) == 0 && firmware_reboots == 1);

    use_sbr = true;
    assert(recover(&fixture) == 0 && firmware_reboots == 1);
    assert(fixture.dev.dev_state == DXRT_STATE_READY && !fixture.dev.recovering);
    finish_recovery();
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
    puts("PASS 3 probe publishes link UP and open retains the detached binding");
    test_runtime_pm();
    puts("PASS 4 runtime PM reference survives until detach and unwinds on failure");
    test_repeat_restore();
    puts("PASS 5 repeat PCI restore and probe snapshot fallback");
    test_failed_reinit();
    puts("PASS 6 failed PCIe reinit leaves the link DOWN");
    test_bridge_dllla();
    puts("PASS 7 DLLLA comes from a reporting upstream port");
    test_high_queue();
    puts("PASS 8 high queue maps to BAR3 + 0x9e00 and uses its doorbells");
    test_bar_mapping();
    puts("PASS 9 each BAR maps once and probe returns mapping errors");
    test_manual_recovery(true);
    puts("PASS 10 failed manual recovery wakes waiters and stays fenced until a successful retry");
    test_manual_recovery(false);
    puts("PASS 11 manual recovery can be retried with link monitoring off");
    test_fenced_events_sleep();
    puts("PASS 12 event readers sleep on a fenced binding and receive real events");
    test_link_events_during_manual_recovery();
    puts("PASS 13 link events preserve the manual recovery fence");
    test_link_owned_recovery();
    puts("PASS 14 genuine link recovery still hands off to the readiness probe");
    test_unread_channels();
    puts("PASS 15 one unreadable channel allows a firmware reboot and keeps held buffers");
    test_endpoint_reset_type();
    puts("PASS 16 FLR requires a firmware reboot and SBR already performs it");
    test_down_cleans_up_in_every_state();
    puts("PASS 17 DOWN invalidates queues and wakes all waiters in every state");
    test_down_retries_state_change();
    puts("PASS 18 DOWN retries if the state changes");
    test_remove_drains_event_waiters();
    puts("PASS 19 detach releases both event waiters and drains the binding");
    test_v2_empty_queue_race();
    puts("PASS 20 EVENT_V2 stays cancellable if the queue empties before dequeue");
    test_fast_link_loss();
    puts("PASS 21 inaccessible fast queue handshakes allow automatic link recovery");
    test_firmware_hang_survives_link_repair();
    puts("PASS 22 a genuine firmware timeout survives link repair");
    test_fenced_manual_recovery_refuses_handoff();
    puts("PASS 23 EAGAIN keeps all firmware fences until manual reboot");
    test_detach_during_manual_recovery();
    puts("PASS 24 detach during manual recovery leaves a fenced terminal state");
    test_new_binding_uses_v011_probe_rules();
    puts("PASS 25 re-probe refreshes the binding and preserves PERM_FAIL");
    test_handoff_rechecks_link_up();
    puts("PASS 26 handoff rechecks UP after releasing the recovery mutex");
    test_failed_reset_publishes_state_before_wake();
    puts("PASS 27 reset failure publishes WAITING_USER before waking readers");
    test_reboot_timeout_wakes_legacy_event();
    puts("PASS 28 a firmware reboot timeout wakes legacy EVENT");
    test_reboot_requires_readable_drop();
    puts("PASS 29 all-ones reads cannot stand in for a firmware reboot");
    test_probe_retries_after_unreadable_link();
    puts("PASS 30 readiness retries inaccessible BARs without a firmware fence");
    return 0;
}
