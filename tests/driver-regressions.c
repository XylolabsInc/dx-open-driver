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
#define DX_RECOVERY_REASON_NONE 0
#define DX_RECOVERY_REASON_CPU_RESET 3
#define DX_RECOVERY_REASON_FW_UPDATE 4
#define DX_RECOVERY_REASON_FW_UPDATE_NODLMSG 5
#define DX_RECOVERY_STARTED 1
#define DX_RECOVERY_DONE 2
#define DX_RECOVERY_FW_HANG 3
#define DX_RECOVERY_PERM_FAIL 4
#define DXRT_FW_REBOOT_ACK_WINDOW_MS 2000
#define DXRT_STABLE_CHECK_ACK_TIMEOUT_MS 1000
#define DXRT_CMD_PCIE 29
#define DXRT_CMD_RECOVERY 25
#define DX_PCIE_PING 4
#define DX_PCIE_STABLE_CHECK 7
#define DX_PCIE_PING_MAGIC 0x50494e47u
#define DX_PCIE_PONG_MAGIC 0x504f4e47u
#define MAX_PCIE_CH_NUM 3
#define MAX_DEV_NUM 8
#define NSEC_PER_USEC 1000
#define NSEC_PER_MSEC 1000000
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
#define atomic_read(p) mock_atomic_read(p)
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
#define pr_warn(fmt, ...) mock_warn(fmt)
#define pr_err(...) ((void)0)
#define pr_debug(...) ((void)0)
#define pr_warn_ratelimited(fmt, ...) mock_warn_ratelimited(fmt)
#define dbg_irq(...) ((void)0)
#define pci_info(pdev, ...) ((void)(pdev))
#define pci_err(pdev, ...) ((void)(pdev))
#define kfree(ptr) mock_free(ptr)
#define kmalloc(size, flags) malloc(size)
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
struct work_struct { int unused; };
struct delayed_work {
    struct work_struct work;
    bool pending, disabled;
    void (*finish_running)(struct delayed_work *);
};
#define to_delayed_work(ptr) container_of(ptr, struct delayed_work, work)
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
typedef struct { int cmd, sub_cmd; void *data; u32 size; } dxrt_message_t;
typedef struct { u32 req_id; } dxrt_request_acc_t;
typedef struct { u32 ready_flags; } dx_download_msg;
typedef struct { u32 cmd, sub_cmd, ack, size; u8 data[64]; } dxrt_device_message_t;
#define sizeof_field(type, member) sizeof(((type *)0)->member)
typedef struct { u32 magic, seq, flags, resv; } dx_pcie_ping_req_t;
typedef struct { u32 magic, seq, ready_flags, resv, fw_ver, uptime_ms, resv0, resv1; }
    dx_pcie_pong_resp_t;
typedef int atomic_t;
#define ATOMIC_INIT(n) (n)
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
    int recovery_count, recovery_fail_count;
    bool recovery_lock, late_ready;
    unsigned long perm_fail_window_start;
    u32 perm_fail_count_in_window;
    u64 last_recovery_jiffies;
    u64 mem_addr, mem_size;
    unsigned int num_dma_ch;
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
static const int *interrupt_read;
static struct mutex *interrupt_read_mutex;
static bool interrupt_read_while_locked;
static struct mutex *interrupt_mutex;
static unsigned int skip_mutex_interrupt;
static void (*interrupt_recovery)(void);
static bool deferred_interrupt;
static struct dxdev *recovering_dev;
static unsigned int writes, mapped_bars;
static int failed_bar = -1;

static int mock_atomic_read(const int *value)
{
    int result = *value;

    if (value == interrupt_read &&
        (!interrupt_read_mutex ||
         interrupt_read_mutex->locked == interrupt_read_while_locked)) {
        interrupt_read = NULL;
        interrupt_read_mutex = NULL;
        if (recovering_dev->recovery_lock)
            deferred_interrupt = true;
        else
            interrupt_recovery();
    }
    return result;
}

#define spin_lock(lock) do { assert(!*(lock)); *(lock) = true; } while (0)
static void spin_unlock(bool *lock)
{
    assert(*lock);
    *lock = false;
    if (deferred_interrupt && lock == &recovering_dev->recovery_lock) {
        deferred_interrupt = false;
        interrupt_recovery();
    }
}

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
static void mutex_lock(struct mutex *lock)
{
    assert(!lock->locked);
    if (lock == interrupt_mutex) {
        if (skip_mutex_interrupt) {
            skip_mutex_interrupt--;
        } else {
            interrupt_mutex = NULL;
            interrupt_recovery();
        }
    }
    lock->locked = true;
}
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
    assert(!recovering_dev || !recovering_dev->recovery_lock);
    jiffies += ms;
    if (after_sleep)
        after_sleep();
}
#define usleep_range(min, max) msleep(1)
static u64 ktime_get_ns(void)
{
    static u64 ticks;

    return jiffies * (u64)NSEC_PER_MSEC + ticks++;
}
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

static unsigned int locked_notify_delays, notify_warnings, notify_reads, payload_warnings;
static u32 *mailbox_doorbell, *notify_enable;
static void ring_mailbox(void);

static u32 readl(const void *addr)
{
    if (addr == notify_enable)
        notify_reads++;
    return *(const u32 *)addr;
}

static void writel(u32 value, void *addr)
{
    *(u32 *)addr = value;
    writes++;
    if (addr == mailbox_doorbell)
        ring_mailbox();
}

static void udelay(unsigned int us)
{
    if (recovering_dev && recovering_dev->recovery_lock)
        locked_notify_delays++;
}

static void mock_warn_ratelimited(const char *fmt)
{
    if (strstr(fmt, "notify interface not ready"))
        notify_warnings++;
}

static void mock_warn(const char *fmt)
{
    if (strstr(fmt, "payload copy failed"))
        payload_warnings++;
}

static unsigned int v1_enqueues, v2_enqueues, queue_acks, lock_doorbells, request_doorbells;
static unsigned int mailbox_reads;
static unsigned int dxrt_fw_reboot_ready_timeout_ms = 30000;
static unsigned int dxrt_late_ready_window_ms = 120000;
static unsigned int dxrt_dlmsg_ready_timeout_ms = 10;
static unsigned int dxrt_ping_timeout_ms = 10;
static unsigned int dxrt_perm_fail_window_ms = 1000;
static unsigned int dxrt_perm_fail_max_retries = 3;
static unsigned int recovery_events[DX_RECOVERY_PERM_FAIL + 1];
static unsigned int ping_commands, stable_checks, recovery_commands, stale_mailbox_writes;
static unsigned int init_completed_calls;
static int reset_dma_result;
static bool fail_ping, hold_stable_ack;
static void (*after_reset_dma)(void), (*after_user_copy)(void);
static void (*flush_readiness)(struct delayed_work *);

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

static bool dx_dlmsg_wait_mailbox_ready(dx_download_msg *dl, unsigned int timeout_ms)
{
    return dx_dlmsg_mailbox_ready(dl);
}

static dx_download_msg *dx_pcie_get_dl_area(u32 id)
{
    return recovering_dev->dl;
}

static void observe_mailbox_write(void)
{
    assert(recovering_dev->msg_lock.locked);
    if (binding->link_state == DX_LINK_DOWN)
        stale_mailbox_writes++;
}

#define DXRT_MSG_DATA_ADDR(dev) ((dev)->msg->data)
#define dx_read32(ptr, type, member) ((ptr)->member)
#define dx_write32(ptr, type, member, value) \
    (observe_mailbox_write(), (ptr)->member = (value))
#define dx_msg_write32(dev, member, value) \
    dx_write32((dev)->msg, dxrt_device_message_t, member, value)
#define dx_memcpy_fromio32 memcpy

static void dx_memcpy_toio32(void *dst, const void *src, size_t size)
{
    observe_mailbox_write();
    memcpy(dst, src, size);
}

static size_t copy_from_user(void *dst, const void *src, size_t size)
{
    assert(!recovering_dev->recovery_lock);
    if (!src)
        return size;
    memcpy(dst, src, size);
    if (after_user_copy)
        after_user_copy();
    return 0;
}

static void ring_mailbox(void)
{
    dxrt_device_message_t *mailbox = recovering_dev->msg;

    observe_mailbox_write();
    if (mailbox->cmd == DXRT_CMD_RECOVERY) {
        recovery_commands++;
    } else if (mailbox->sub_cmd == DX_PCIE_STABLE_CHECK) {
        assert(mailbox->cmd == DXRT_CMD_PCIE);
        stable_checks++;
        mailbox->ack = !hold_stable_ack;
    } else {
        dx_pcie_ping_req_t req;

        assert(mailbox->cmd == DXRT_CMD_PCIE && mailbox->sub_cmd == DX_PCIE_PING);
        assert(mailbox->size == sizeof(req));
        memcpy(&req, mailbox->data, sizeof(req));
        assert(req.magic == DX_PCIE_PING_MAGIC);
        ping_commands++;
        if (fail_ping) {
            mailbox->ack = U32_MAX;
            interrupt_read = &recovering_dev->dev_state;
            interrupt_read_mutex = &recovering_dev->msg_lock;
            interrupt_read_while_locked = false;
        } else {
            dx_pcie_pong_resp_t resp = { .magic = DX_PCIE_PONG_MAGIC, .seq = req.seq };

            memcpy(mailbox->data, &resp, sizeof(resp));
            mailbox->size = sizeof(resp);
            mailbox->ack = 1;
        }
    }
}
static void dx_pcie_set_init_completed(int id) { init_completed_calls++; }
static void dx_pcie_clear_response_queue(int id) {}
static void dxrt_clear_all_pending(struct dxdev *dev) {}
static void clear_queue_list(struct dxdev *dev) {}
static void emit_recovery_event(struct dxdev *dev, int event, u32 reason)
{
    recovery_events[event]++;
    if (binding && binding->dx_msg)
        binding->dx_msg->event_queue.count++;
}
static int dx_pcie_reset_dma_channels(int id)
{
    if (after_reset_dma)
        after_reset_dma();
    return reset_dma_result;
}
static void dxrt_enable_queue(dxrt_queue_t *queue) { queue->enable = 1; }
static void dxrt_disable_queue(dxrt_queue_t *queue) { queue->enable = 0; }
static void dx_dlmsg_log_state(dx_download_msg *dl, int id, const char *tag) {}
static void flush_delayed_work(struct delayed_work *work)
{
    assert(flush_readiness);
    flush_readiness(work);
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

struct recovery_fixture {
    struct pci_dev pdev;
    struct dw_edma dw;
    struct dx_pcie_msg pcie_msg;
    u32 notify[EP_IRQ_MSG_EN_OFFSET / sizeof(u32) + 1];
    dx_download_msg fw;
    dxrt_device_message_t mailbox;
    struct dxdev dev;
    struct dxrt_file_ctx ctx;
};

static void setup_recovery(struct recovery_fixture *fixture, dxrt_dev_state_t state)
{
    *fixture = (struct recovery_fixture) {
        .pdev = endpoint(),
        .dw = {
            .pdev = &fixture->pdev, .dev_state = DX_DEV_LIVE, .link_state = DX_LINK_UP,
            .dx_ver = 3, .dx_msg = &fixture->pcie_msg,
        },
        .pcie_msg = { .notify = fixture->notify },
        .fw = { .ready_flags = DX_DLMSG_READY_MAILBOX_READY },
        .dev = { .type = DX_ACC, .dl = &fixture->fw, .msg = &fixture->mailbox,
                 .dev_state = state },
        .ctx = { .dx = &fixture->dev, .binding = &fixture->dw },
    };
    binding = &fixture->dw;
    dx_dev_publish(binding);
    assert(dx_pcie_io_begin(0, binding) == binding);
    recovering_dev = &fixture->dev;
    mailbox_doorbell = dx_notify_addr(&fixture->pcie_msg, EP_IRQ_MSG_OFFSET);
    notify_enable = dx_notify_addr(&fixture->pcie_msg, EP_IRQ_MSG_EN_OFFSET);
    *notify_enable = 1;
    ping_commands = stable_checks = recovery_commands = stale_mailbox_writes = 0;
    init_completed_calls = 0;
    reset_dma_result = 0;
    locked_notify_delays = notify_reads = notify_warnings = payload_warnings = 0;
    memset(recovery_events, 0, sizeof(recovery_events));
}

static void finish_recovery(void)
{
    assert(!recovering_dev->recovery_lock && !recovering_dev->recovery_mutex.locked &&
           !recovering_dev->msg_lock.locked);
    assert(!interrupt_read && !interrupt_mutex && !deferred_interrupt && !after_sleep);
    dx_pcie_io_end(binding);
    interrupt_recovery = NULL;
    recovering_dev = NULL;
    binding = NULL;
    mailbox_doorbell = notify_enable = NULL;
}

static void detach_during_recovery(void)
{
    dx_dev_unpublish(binding);
    assert(binding->io_users == 1 && !binding->io_drained.done);
}

static void link_up_during_manual_recovery(void)
{
    dxrt_link_event_notify(0, DX_PCIE_LINK_EV_UP, recovering_dev);
}

static void test_recovery_wait(bool phase_b, bool detach)
{
    struct recovery_fixture fixture;
    struct dxdev *dev = &fixture.dev;
    dxrt_message_t cmd = { .cmd = DXRT_CMD_RECOVERY };
    unsigned long started = jiffies;

    setup_recovery(&fixture, detach ? DXRT_STATE_READY : DXRT_STATE_PERM_FAIL);
    if (phase_b)
        fixture.fw.ready_flags = 0;
    mailbox_reads = 0;
    after_sleep = detach ? detach_during_recovery : link_up_during_manual_recovery;
    assert(dxrt_recovery_device(dev, &cmd, &fixture.ctx) == -EAGAIN);
    after_sleep = NULL;
    assert(jiffies - started == 20 && mailbox_reads == (phase_b ? 2U : 1U));
    assert(recovery_commands == 1 && dev->recovering);
    if (detach) {
        assert(dev->dev_state == DXRT_STATE_RECOVERING && dev->recovery_epoch == 1);
        assert(fixture.dw.io_users == 1);
    } else {
        assert(dev->dev_state == DXRT_STATE_TRANSPORT_OK && dev->recovery_epoch == 2);
        assert(dev->recovery_ready_work.pending);
    }
    finish_recovery();
    assert(fixture.dw.io_drained.done == detach);
}

static void link_down_during_readiness(void)
{
    binding->link_state = DX_LINK_DOWN;
    dxrt_link_event_notify(0, DX_PCIE_LINK_EV_DOWN, recovering_dev);
    after_sleep = NULL;
}

enum readiness_interleave { NO_LINK_DOWN, BEFORE_READY, BEFORE_FW_HANG,
                            BEFORE_STABLE_CHECK, DURING_STABLE_ACK };

static bool test_readiness_publication(enum readiness_interleave when)
{
    struct recovery_fixture fixture;
    struct dxdev *dev = &fixture.dev;
    bool ok;

    setup_recovery(&fixture, DXRT_STATE_TRANSPORT_OK);
    dev->recovering = 1;
    dev->recovery_epoch = 1;
    dev->last_recovery_reason = DX_RECOVERY_REASON_LINK_FLAP;
    interrupt_recovery = when == NO_LINK_DOWN ? NULL : link_down_during_readiness;

    /* In main, the worker has passed its last check when it takes the
     * first fast-ACK queue mutex or reads the state after the failed PING. */
    if (when == BEFORE_READY)
        interrupt_mutex = &dev->request_queue_mutex;
    if (when == BEFORE_STABLE_CHECK) {
        interrupt_mutex = &dev->msg_lock;
        skip_mutex_interrupt = 1; /* PING acquires msg_lock first. */
    }
    fail_ping = when == BEFORE_FW_HANG;
    hold_stable_ack = when == DURING_STABLE_ACK;
    if (hold_stable_ack)
        after_sleep = link_down_during_readiness;

    dxrt_recovery_ready_work_fn(&dev->recovery_ready_work.work);

    assert(ping_commands == 1);
    if (when == NO_LINK_DOWN) {
        ok = dev->recovery_epoch == 1 && dev->dev_state == DXRT_STATE_READY &&
             !dev->recovering && dev->recovery_count == 1 &&
             recovery_events[DX_RECOVERY_DONE] == 1 && stable_checks == 1;
    } else {
        bool ready_before_down = when == BEFORE_STABLE_CHECK || when == DURING_STABLE_ACK;

        ok = dev->recovery_epoch == 2 && dev->dev_state == DXRT_STATE_RECOVERING &&
             dev->recovering && dev->recovery_count == ready_before_down &&
             !dev->recovery_fail_count && !dev->late_ready_work.pending &&
             dev->response_wq[0] == 1 + ready_before_down &&
             recovery_events[DX_RECOVERY_STARTED] == 1 &&
             recovery_events[DX_RECOVERY_DONE] == 0 &&
             recovery_events[DX_RECOVERY_FW_HANG] == 0 &&
             recovery_events[DX_RECOVERY_PERM_FAIL] == 0 &&
             stable_checks == (when == DURING_STABLE_ACK) &&
             fixture.mailbox.sub_cmd ==
                 (when == DURING_STABLE_ACK ? DX_PCIE_STABLE_CHECK : DX_PCIE_PING);
    }
    if (!ok)
        fprintf(stderr, "FAIL readiness interleave %d: epoch=%d state=%d recovering=%d "
                "wakeups=%d STARTED=%u DONE=%u FW_HANG=%u STABLE_CHECK=%u\n",
                when, dev->recovery_epoch, dev->dev_state, dev->recovering,
                dev->response_wq[0], recovery_events[DX_RECOVERY_STARTED],
                recovery_events[DX_RECOVERY_DONE], recovery_events[DX_RECOVERY_FW_HANG],
                stable_checks);
    fail_ping = hold_stable_ack = false;
    finish_recovery();
    return ok;
}

static void test_ping_submission(void)
{
    struct recovery_fixture fixture;
    struct dxdev *dev = &fixture.dev;

    setup_recovery(&fixture, DXRT_STATE_TRANSPORT_OK);
    /* Link-down arrives after the final state read. A competing callback
     * can run there only if the submission does not hold recovery_lock. */
    interrupt_read = &dev->dev_state;
    interrupt_read_mutex = &dev->msg_lock;
    interrupt_read_while_locked = true;
    interrupt_recovery = link_down_during_readiness;

    assert(fw_ping_probe(dev, dxrt_ping_timeout_ms, dev->recovery_epoch) == -EAGAIN);
    assert(stale_mailbox_writes == 0 && ping_commands == 1);
    assert(dev->dev_state == DXRT_STATE_RECOVERING && dev->recovery_epoch == 1);
    finish_recovery();
}

static void enable_notify_after_sleep(void)
{
    assert(recovering_dev->msg_lock.locked && !recovering_dev->recovery_lock);
    *notify_enable = 1;
    after_sleep = NULL;
}

static void test_notify_retry(void)
{
    struct recovery_fixture fixture;

    setup_recovery(&fixture, DXRT_STATE_READY);
    *notify_enable = 0;
    after_sleep = enable_notify_after_sleep;
    fw_send_stable_check(&fixture.dev, fixture.dev.recovery_epoch);
    assert(locked_notify_delays == 0 && notify_reads == 2 && stable_checks == 1);
    assert(notify_warnings == 0);
    finish_recovery();

    setup_recovery(&fixture, DXRT_STATE_READY);
    *notify_enable = 0;
    after_sleep = link_down_during_readiness;
    fw_send_stable_check(&fixture.dev, fixture.dev.recovery_epoch);
    assert(notify_reads == 1 && stable_checks == 0 && stale_mailbox_writes == 0);
    assert(fixture.dev.dev_state == DXRT_STATE_RECOVERING);
    finish_recovery();
}

static void pong_before_doorbell(void)
{
    dxrt_device_message_t *mailbox = recovering_dev->msg;
    dx_pcie_ping_req_t req;
    dx_pcie_pong_resp_t pong = { .magic = DX_PCIE_PONG_MAGIC };

    assert(mailbox->cmd == DXRT_CMD_PCIE && mailbox->sub_cmd == DX_PCIE_PING);
    assert(mailbox->ack == 0 && mailbox->size == sizeof(req));
    memcpy(&req, mailbox->data, sizeof(req));
    assert(req.magic == DX_PCIE_PING_MAGIC);
    pong.seq = req.seq;

    memcpy(mailbox->data, &pong, sizeof(pong));
    mailbox->size = sizeof(pong);
    mailbox->ack = 1;
    after_sleep = NULL;
}

static void test_reply_during_notify_retry(void)
{
    struct recovery_fixture fixture;
    struct dxdev *dev = &fixture.dev;

    setup_recovery(&fixture, DXRT_STATE_TRANSPORT_OK);
    *notify_enable = 0;
    after_sleep = pong_before_doorbell;
    assert(fw_ping_probe(dev, dxrt_ping_timeout_ms, dev->recovery_epoch) == 0);
    assert(notify_reads > 1 && notify_warnings == 1 && ping_commands == 0);
    assert(fixture.mailbox.ack == 1 && fixture.mailbox.size == sizeof(dx_pcie_pong_resp_t));
    finish_recovery();
}

static void test_wait_after_notify_timeout(void)
{
    struct recovery_fixture fixture;
    struct dxdev *dev = &fixture.dev;
    dxrt_message_t cmd = { .cmd = DXRT_CMD_RECOVERY };
    unsigned long started;

    setup_recovery(&fixture, DXRT_STATE_TRANSPORT_OK);
    *notify_enable = 0;
    started = jiffies;
    assert(fw_ping_probe(dev, dxrt_ping_timeout_ms, dev->recovery_epoch) == -ETIMEDOUT);
    assert(jiffies - started == 10 + dxrt_ping_timeout_ms);
    assert(notify_reads > 1 && notify_warnings == 1 && ping_commands == 0);
    finish_recovery();

    setup_recovery(&fixture, DXRT_STATE_READY);
    *notify_enable = 0;
    started = jiffies;
    fw_send_stable_check(dev, dev->recovery_epoch);
    assert(jiffies - started == 10 + DXRT_STABLE_CHECK_ACK_TIMEOUT_MS);
    assert(notify_reads > 1 && notify_warnings == 1 && stable_checks == 0);
    finish_recovery();

    setup_recovery(&fixture, DXRT_STATE_RECOVERING);
    *notify_enable = 0;
    started = jiffies;
    mailbox_reads = 0;
    assert(dxrt_wait_fw_reboot_complete(dev, &cmd, &fixture.ctx,
                                       dev->recovery_epoch) == -ETIMEDOUT);
    assert(jiffies - started == 10 + DXRT_FW_CMD_ACK_WINDOW_MS && mailbox_reads > 1);
    assert(notify_reads > 1 && notify_warnings == 1 && recovery_commands == 0);
    finish_recovery();
}

static void test_notify_without_retry(void)
{
    static const struct {
        u32 id, version, enabled;
        bool shutting_down, offline;
        unsigned int reads, warnings, wait_ms;
    } cases[] = {
        { 0, 4, 0, false, false, 0, 0, DXRT_STABLE_CHECK_ACK_TIMEOUT_MS },
        { 0, 3, 0, true,  false, 0, 0, DXRT_STABLE_CHECK_ACK_TIMEOUT_MS },
        { 0, 3, 0, false, true,  0, 0, DXRT_STABLE_CHECK_ACK_TIMEOUT_MS },
        { 1, 3, 0, false, false, 0, 0, 0 },
        { 0, 3, U32_MAX, false, false, 1, 1, DXRT_STABLE_CHECK_ACK_TIMEOUT_MS },
    };

    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        struct recovery_fixture fixture;
        unsigned long started = jiffies;

        setup_recovery(&fixture, DXRT_STATE_READY);
        fixture.dev.id = cases[i].id;
        fixture.dw.dx_ver = cases[i].version;
        fixture.dw.shutting_down = cases[i].shutting_down;
        fixture.pdev.offline = cases[i].offline;
        *notify_enable = cases[i].enabled;
        fw_send_stable_check(&fixture.dev, fixture.dev.recovery_epoch);
        assert(jiffies - started == cases[i].wait_ms);
        assert(notify_reads == cases[i].reads && notify_warnings == cases[i].warnings);
        assert(stable_checks == 0);
        finish_recovery();
    }
}

static void fw_mailbox_ready(void)
{
    recovering_dev->dl->ready_flags = DX_DLMSG_READY_MAILBOX_READY;
    after_sleep = NULL;
}

static void fw_mailbox_down(void)
{
    recovering_dev->dl->ready_flags = 0;
    after_sleep = fw_mailbox_ready;
}

static void run_late_ready(void)
{
    fw_mailbox_ready();
    recovering_dev->late_ready_work.pending = false;
    dxrt_late_ready_work_fn(&recovering_dev->late_ready_work.work);
}

static void flush_timed_out_readiness(struct delayed_work *work)
{
    recovering_dev->dl->ready_flags = 0;
    work->pending = false;
    dxrt_recovery_ready_work_fn(&work->work);
    assert(recovering_dev->dev_state == DXRT_STATE_FW_HANG);
    assert(recovering_dev->late_ready_work.pending);
    /* Run the late watch as the ioctl snapshots FW_HANG after the flush. */
    interrupt_read = &recovering_dev->dev_state;
    interrupt_recovery = run_late_ready;
}

static void test_manual_late_ready(void)
{
    struct recovery_fixture fixture;
    struct dxdev *dev = &fixture.dev;
    dxrt_message_t cmd = { .cmd = DXRT_CMD_RECOVERY };

    setup_recovery(&fixture, DXRT_STATE_READY);
    after_sleep = fw_mailbox_down;
    flush_readiness = flush_timed_out_readiness;
    assert(dxrt_recovery_device(dev, &cmd, &fixture.ctx) == -EIO);
    flush_readiness = NULL;

    assert(dev->dev_state == DXRT_STATE_TRANSPORT_OK && dev->recovery_epoch == 1);
    assert(dev->late_ready && dev->recovery_ready_work.pending);
    dev->recovery_ready_work.pending = false;
    dxrt_recovery_ready_work_fn(&dev->recovery_ready_work.work);
    assert(dev->dev_state == DXRT_STATE_READY && recovery_events[DX_RECOVERY_DONE] == 1);
    finish_recovery();
}

static void test_superseded_manual_recovery(bool during_copy)
{
    struct recovery_fixture fixture;
    u32 payload = 1;
    dxrt_message_t cmd = { .cmd = DXRT_CMD_RECOVERY, .data = &payload, .size = sizeof(payload) };

    setup_recovery(&fixture, DXRT_STATE_READY);
    if (during_copy)
        after_user_copy = link_down_during_readiness;
    else
        after_reset_dma = link_down_during_readiness;
    assert(dxrt_recovery_device(&fixture.dev, &cmd, &fixture.ctx) == -EAGAIN);
    after_user_copy = after_reset_dma = NULL;

    assert(fixture.dev.recovery_epoch == 2 && fixture.dev.dev_state == DXRT_STATE_RECOVERING);
    assert(fixture.pcie_msg.event_queue.count == 1 && recovery_events[DX_RECOVERY_STARTED] == 1);
    assert(fixture.mailbox.cmd == 0 && recovery_commands == 0 && stale_mailbox_writes == 0);
    assert(memcmp(fixture.mailbox.data, (u8[sizeof(payload)]){0}, sizeof(payload)) == 0);
    finish_recovery();
}

static void test_manual_link_up_after_dma_reset(void)
{
    struct recovery_fixture fixture;
    dxrt_message_t cmd = { .cmd = DXRT_CMD_RECOVERY };

    setup_recovery(&fixture, DXRT_STATE_PERM_FAIL);
    fixture.pcie_msg.event_queue.count = 1;
    after_reset_dma = link_up_during_manual_recovery;
    assert(dxrt_recovery_device(&fixture.dev, &cmd, &fixture.ctx) == -EAGAIN);
    after_reset_dma = NULL;

    assert(fixture.dev.recovery_epoch == 2 && fixture.dev.dev_state == DXRT_STATE_TRANSPORT_OK);
    assert(fixture.dev.recovery_ready_work.pending && fixture.pcie_msg.event_queue.count == 1);
    assert(recovery_commands == 0);
    finish_recovery();
}

static void test_manual_queue_reset(bool link_up, unsigned int interrupted_queue)
{
    struct recovery_fixture fixture;
    struct dxdev *dev = &fixture.dev;
    dxrt_message_t cmd = { .cmd = DXRT_CMD_RECOVERY };
    dxrt_queue_t queues[4] = {};
    struct mutex *locks[] = { &dev->request_queue_mutex, &dev->request_queue1_mutex,
                              &dev->request_queue2_mutex, &dev->request_high_queue_mutex };

    setup_recovery(&fixture, DXRT_STATE_READY);
    dev->request_queue = &queues[0];
    dev->request_queue1 = &queues[1];
    dev->request_queue2 = &queues[2];
    dev->request_high_queue = &queues[3];
    memset(dev->fast_ack_due, true, sizeof(dev->fast_ack_due));
    interrupt_mutex = locks[interrupted_queue];
    interrupt_recovery = link_up ? link_up_during_manual_recovery : link_down_during_readiness;

    assert(dxrt_recovery_device(dev, &cmd, &fixture.ctx) == -EAGAIN);
    assert(dev->recovery_epoch == 2);
    assert(dev->dev_state == (link_up ? DXRT_STATE_TRANSPORT_OK : DXRT_STATE_RECOVERING));
    for (unsigned int i = 0; i < sizeof(queues) / sizeof(queues[0]); i++) {
        assert(queues[i].enable == (i < interrupted_queue));
        assert(!locks[i]->locked);
    }
    for (unsigned int i = 0; i < sizeof(dev->fast_ack_due) / sizeof(dev->fast_ack_due[0]); i++)
        assert(dev->fast_ack_due[i] == (i >= interrupted_queue));
    assert(recovery_commands == 0);
    finish_recovery();
}

static void test_manual_payload(void)
{
    struct recovery_fixture fixture;
    struct dxdev *dev = &fixture.dev;
    u8 payload[] = { 1, 2, 3, 4, 5, 6, 7 };
    dxrt_message_t cmd = { .cmd = DXRT_CMD_RECOVERY, .data = payload, .size = sizeof(payload) };

    setup_recovery(&fixture, DXRT_STATE_RECOVERING);
    assert(dxrt_wait_fw_reboot_complete(dev, &cmd, &fixture.ctx, dev->recovery_epoch) == -ETIMEDOUT);
    assert(memcmp(fixture.mailbox.data, payload, sizeof(payload)) == 0);
    assert(fixture.mailbox.data[sizeof(payload)] == 0 && fixture.mailbox.size == sizeof(payload));
    assert(recovery_commands == 1 && payload_warnings == 0);
    finish_recovery();

    setup_recovery(&fixture, DXRT_STATE_RECOVERING);
    cmd.data = NULL;
    assert(dxrt_wait_fw_reboot_complete(dev, &cmd, &fixture.ctx, dev->recovery_epoch) == -ETIMEDOUT);
    assert(memcmp(fixture.mailbox.data, (u8[sizeof(payload)]){0}, sizeof(payload)) == 0);
    assert(fixture.mailbox.size == sizeof(payload) && recovery_commands == 1 && payload_warnings == 1);
    finish_recovery();

    setup_recovery(&fixture, DXRT_STATE_RECOVERING);
    cmd.data = payload;
    after_user_copy = detach_during_recovery;
    assert(dxrt_wait_fw_reboot_complete(dev, &cmd, &fixture.ctx, dev->recovery_epoch) == -ENODEV);
    after_user_copy = NULL;
    assert(memcmp(fixture.mailbox.data, (u8[sizeof(payload)]){0}, sizeof(payload)) == 0);
    assert(fixture.mailbox.cmd == 0 && recovery_commands == 0);
    finish_recovery();
}

static void test_link_up_during_readiness(void)
{
    struct recovery_fixture fixture;
    struct dxdev *dev = &fixture.dev;

    setup_recovery(&fixture, DXRT_STATE_TRANSPORT_OK);
    dev->recovering = 1;
    /* Publish a new TRANSPORT_OK after the first probe's PONG. */
    interrupt_mutex = &dev->request_queue_mutex;
    interrupt_recovery = link_up_during_manual_recovery;
    dxrt_recovery_ready_work_fn(&dev->recovery_ready_work.work);
    assert(dev->dev_state == DXRT_STATE_TRANSPORT_OK && dev->recovering);
    assert(dev->recovery_epoch == 1 && dev->recovery_ready_work.pending);
    assert(ping_commands == 1 && stable_checks == 0 && recovery_events[DX_RECOVERY_DONE] == 0);

    dev->recovery_ready_work.pending = false;
    dxrt_recovery_ready_work_fn(&dev->recovery_ready_work.work);
    assert(dev->dev_state == DXRT_STATE_READY && !dev->recovering);
    assert(ping_commands == 2 && stable_checks == 1 && recovery_events[DX_RECOVERY_DONE] == 1);
    finish_recovery();
}

static void test_manual_endpoint_reset(bool superseded)
{
    struct recovery_fixture fixture;
    struct dxdev *dev = &fixture.dev;
    dxrt_message_t cmd = { .cmd = DXRT_CMD_RECOVERY };
    dxrt_queue_t queue = {};

    setup_recovery(&fixture, DXRT_STATE_READY);
    reset_dma_result = 1;
    dev->request_queue = &queue;
    if (superseded) {
        interrupt_mutex = &dev->request_queue_mutex;
        interrupt_recovery = link_down_during_readiness;
    }

    assert(dxrt_recovery_device(dev, &cmd, &fixture.ctx) == (superseded ? -EAGAIN : 0));
    assert(dev->dev_state == (superseded ? DXRT_STATE_RECOVERING : DXRT_STATE_READY));
    assert(dev->recovering == superseded && init_completed_calls == (superseded ? 0U : 1U));
    assert(recovery_commands == 0);
    finish_recovery();
}

static void link_up_at_reboot_deadline(void)
{
    after_sleep = NULL;
    jiffies += dxrt_fw_reboot_ready_timeout_ms;
    /* Deliver link-up after the last poll takes its epoch snapshot. */
    interrupt_read = &recovering_dev->recovery_epoch;
    interrupt_recovery = link_up_during_manual_recovery;
}

static void test_superseded_reboot_timeout(bool phase_b)
{
    struct recovery_fixture fixture;
    struct dxdev *dev = &fixture.dev;
    dxrt_message_t cmd = { .cmd = DXRT_CMD_RECOVERY };

    setup_recovery(&fixture, DXRT_STATE_PERM_FAIL);
    if (phase_b)
        fixture.fw.ready_flags = 0;
    after_sleep = link_up_at_reboot_deadline;
    assert(dxrt_recovery_device(dev, &cmd, &fixture.ctx) == -EAGAIN);
    assert(dev->recovery_epoch == 2 && dev->dev_state == DXRT_STATE_TRANSPORT_OK);
    assert(dev->recovery_ready_work.pending && recovery_commands == 1);
    assert(init_completed_calls == 1); /* Only the link-up callback. */
    finish_recovery();
}

static void test_range_bounds(void)
{
    const u64 lo = 0x10000000, end = lo + 0x10000;

    assert(dxrt_range_ok(lo, end, lo, 0x10000));
    assert(dxrt_range_ok(lo, end, end - 64, 64));
    assert(dxrt_range_ok(lo, end, end, 0));
    assert(!dxrt_range_ok(lo, end, end - 64, 65));
    assert(!dxrt_range_ok(lo, end, lo - 1, 1));
    assert(!dxrt_range_ok(lo, end, lo, ~0ULL));
    /* addr + size wraps past zero and would compare below end. */
    assert(!dxrt_range_ok(lo, end, ~0ULL - 0xfff, 0x2000));

    assert(dx_sgdma_len_ok(0x1001, 1));
    assert(dx_sgdma_len_ok(0x1001, UINT32_MAX));
    assert(!dx_sgdma_len_ok(0x1001, 0));
    assert(!dx_sgdma_len_ok(0x1000, (size_t)UINT32_MAX + 1));
    assert(!dx_sgdma_len_ok(ULONG_MAX - 10, 11));
}

int main(void)
{
    bool publication_ok = true;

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
    for (int when = NO_LINK_DOWN; when <= DURING_STABLE_ACK; when++)
        publication_ok &= test_readiness_publication(when);
    if (!publication_ok)
        return 1;
    puts("PASS 12 superseded readiness work cannot publish state, DONE, FW_HANG or STABLE_CHECK");
    test_ping_submission();
    puts("PASS 13 PING validates its epoch through mailbox submission");
    test_notify_retry();
    puts("PASS 14 STABLE_CHECK retries the doorbell with recovery_lock released");
    test_manual_late_ready();
    puts("PASS 15 manual recovery preserves the same-epoch late-ready retry");
    test_superseded_manual_recovery(false);
    test_superseded_manual_recovery(true);
    puts("PASS 16 superseded manual recovery preserves STARTED and skips the recovery command");
    test_wait_after_notify_timeout();
    puts("PASS 17 PING, STABLE_CHECK and RECOVERY keep waiting after a doorbell timeout");
    test_notify_without_retry();
    puts("PASS 18 only a zero enable register on a live supported device is retried");
    test_reply_during_notify_retry();
    puts("PASS 19 doorbell retries preserve a firmware reply written without a doorbell");
    test_manual_link_up_after_dma_reset();
    for (unsigned int i = 0; i < 4; i++) {
        test_manual_queue_reset(false, i);
        test_manual_queue_reset(true, i);
    }
    puts("PASS 20 superseded recovery preserves live events, request queues and fast ACKs");
    test_manual_payload();
    puts("PASS 21 recovery handles byte tails, user copy failure and detach before submission");
    test_link_up_during_readiness();
    puts("PASS 22 link-up supersedes a probe even when transport is already ready");
    test_manual_endpoint_reset(true);
    test_manual_endpoint_reset(false);
    puts("PASS 23 only the current endpoint reset can request re-init and report success");
    test_superseded_reboot_timeout(false);
    test_superseded_reboot_timeout(true);
    puts("PASS 24 a superseded reboot timeout cannot request re-init");
    test_range_bounds();
    puts("PASS 25 window and DMA length checks reject overruns, wraps and empty transfers");
    return 0;
}
