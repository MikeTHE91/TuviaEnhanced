/* GPL-3.0-only. PS Vita power management via ScePower and SceLibKernel. */
#include "paf_ui/vita_power.h"
#include "log.h"
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/power.h>
#include <stddef.h>

enum {
    VT_CLOCK_ARM_BALANCED  = 333,
    VT_CLOCK_BUS_BALANCED  = 166,
    VT_CLOCK_GPU_BALANCED  = 111,
    VT_CLOCK_XBAR_BALANCED = 111,
    VT_CLOCK_ARM_PLAYBACK  = 444,
    VT_CLOCK_BUS_PLAYBACK  = 222,
    VT_CLOCK_GPU_PLAYBACK  = 222,
    VT_CLOCK_XBAR_PLAYBACK = 166,
};

static SceUID g_power_cb = -1;
static int g_power_registered = 0;
static int g_boost_active = -1;
static unsigned g_pending_events = 0;

static int power_callback(int notify_id, int notify_count, int power_info, void *common) {
    (void)notify_id;
    (void)notify_count;
    (void)common;
    const unsigned info = (unsigned)power_info;
    const unsigned suspend_mask = (unsigned)SCE_POWER_CB_APP_SUSPEND |
                                  (unsigned)SCE_POWER_CB_SYSTEM_SUSPEND |
                                  (unsigned)SCE_POWER_CB_THERMAL_SUSPEND |
                                  (unsigned)SCE_POWER_CB_LOW_BATTERY_SUSPEND;
    const unsigned resume_mask = (unsigned)SCE_POWER_CB_APP_RESUME |
                                 (unsigned)SCE_POWER_CB_SYSTEM_RESUME |
                                 (unsigned)SCE_POWER_CB_AFTER_SYSTEM_RESUME;
    unsigned flags = 0;
    if (info & suspend_mask) flags |= VT_POWER_EVENT_SUSPEND;
    if (info & resume_mask) flags |= VT_POWER_EVENT_RESUME;
    if (info & (unsigned)SCE_POWER_CB_LOW_BATTERY) flags |= VT_POWER_EVENT_LOW_BAT;
    if (flags) __atomic_fetch_or(&g_pending_events, flags, __ATOMIC_RELEASE);
    return 0;
}

void vt_power_init(void) {
    if (g_power_cb >= 0) return;
    __atomic_store_n(&g_pending_events, 0, __ATOMIC_RELEASE);
    g_boost_active = -1;
    const int percent = scePowerGetBatteryLifePercent();
    const int charging = scePowerIsBatteryCharging();
    vt_log("power: battery=%d%% charging=%d arm=%dMHz",
           percent, charging > 0 ? 1 : 0, scePowerGetArmClockFrequency());
    SceUID cbid = sceKernelCreateCallback("TuviaPowerCb", 0, power_callback, NULL);
    if (cbid < 0) {
        vt_log("power: callback creation failed 0x%08X", (unsigned)cbid);
        return;
    }
    int ret = scePowerRegisterCallback(cbid);
    if (ret < 0) {
        vt_log("power: callback registration failed 0x%08X", (unsigned)ret);
        sceKernelDeleteCallback(cbid);
        return;
    }
    g_power_cb = cbid;
    g_power_registered = 1;
}

void vt_power_shutdown(void) {
    vt_power_set_playback_boost(0);
    if (g_power_registered && g_power_cb >= 0) {
        scePowerUnregisterCallback(g_power_cb);
        g_power_registered = 0;
    }
    if (g_power_cb >= 0) {
        sceKernelDeleteCallback(g_power_cb);
        g_power_cb = -1;
    }
    __atomic_store_n(&g_pending_events, 0, __ATOMIC_RELEASE);
    g_boost_active = -1;
}

unsigned vt_power_poll(void) {
    if (g_power_registered) sceKernelCheckCallback();
    unsigned events = __atomic_exchange_n(&g_pending_events, 0, __ATOMIC_ACQ_REL);
    if (events & VT_POWER_EVENT_SUSPEND) {
        vt_log("power: suspending (battery=%d%%)", scePowerGetBatteryLifePercent());
    }
    if (events & VT_POWER_EVENT_RESUME) {
        vt_log("power: resumed (battery=%d%% charging=%d)",
               scePowerGetBatteryLifePercent(), scePowerIsBatteryCharging() > 0 ? 1 : 0);
    }
    if (events & VT_POWER_EVENT_LOW_BAT) {
        vt_log("power: low battery warning (%d%%)", scePowerGetBatteryLifePercent());
    }
    return events;
}

void vt_power_set_playback_boost(int active) {
    const int want = active ? 1 : 0;
    if (g_boost_active == want) return;
    g_boost_active = want;
    if (want) {
        scePowerSetArmClockFrequency(VT_CLOCK_ARM_PLAYBACK);
        scePowerSetBusClockFrequency(VT_CLOCK_BUS_PLAYBACK);
        scePowerSetGpuClockFrequency(VT_CLOCK_GPU_PLAYBACK);
        scePowerSetGpuXbarClockFrequency(VT_CLOCK_XBAR_PLAYBACK);
    } else {
        scePowerSetArmClockFrequency(VT_CLOCK_ARM_BALANCED);
        scePowerSetBusClockFrequency(VT_CLOCK_BUS_BALANCED);
        scePowerSetGpuClockFrequency(VT_CLOCK_GPU_BALANCED);
        scePowerSetGpuXbarClockFrequency(VT_CLOCK_XBAR_BALANCED);
    }
}

void vt_power_keep_awake(int playing_video, int downloading) {
    if (playing_video) {
        sceKernelPowerTick(SCE_KERNEL_POWER_TICK_DEFAULT);
    } else if (downloading) {
        sceKernelPowerTick(SCE_KERNEL_POWER_TICK_DISABLE_AUTO_SUSPEND);
    }
}
