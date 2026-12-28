"""Unit tests for PS Vita power management (ScePower / SceLibKernel)."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]

HARNESS = r'''
#include "paf_ui/vita_power.h"
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/power.h>
#include <stdarg.h>
#include <stdio.h>

#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); return 1; } } while (0)

static SceKernelCallbackFunction g_cb = NULL;
static void *g_common = NULL;
static int g_cb_id = 42;
static int g_registered = 0;
static int g_deleted = 0;
static int g_pending_power_info = 0;
static int g_arm = 333, g_bus = 166, g_gpu = 111, g_xbar = 111;
static int g_clock_calls = 0;
static int g_tick_default = 0, g_tick_nosuspend = 0;

void vt_log(const char *fmt, ...) { (void)fmt; }

SceUID sceKernelCreateCallback(const char *name, unsigned int attr, SceKernelCallbackFunction func, void *common) {
    (void)name; (void)attr;
    g_cb = func;
    g_common = common;
    return g_cb_id;
}
int sceKernelDeleteCallback(SceUID cbid) { CHECK(cbid == g_cb_id); g_deleted++; g_cb = NULL; return 0; }
int sceKernelCheckCallback(void) {
    if (g_cb && g_pending_power_info) {
        int info = g_pending_power_info;
        g_pending_power_info = 0;
        g_cb(g_cb_id, 1, info, g_common);
    }
    return 0;
}
int scePowerRegisterCallback(int cbid) { CHECK(cbid == g_cb_id); g_registered = 1; return 0; }
int scePowerUnregisterCallback(int cbid) { CHECK(cbid == g_cb_id); g_registered = 0; return 0; }
int scePowerSetArmClockFrequency(int freq) { g_arm = freq; g_clock_calls++; return 0; }
int scePowerSetBusClockFrequency(int freq) { g_bus = freq; g_clock_calls++; return 0; }
int scePowerSetGpuClockFrequency(int freq) { g_gpu = freq; g_clock_calls++; return 0; }
int scePowerSetGpuXbarClockFrequency(int freq) { g_xbar = freq; g_clock_calls++; return 0; }
int scePowerGetArmClockFrequency(void) { return g_arm; }
int scePowerGetBatteryLifePercent(void) { return 78; }
int scePowerIsBatteryCharging(void) { return 1; }
int sceKernelPowerTick(SceKernelPowerTickType type) {
    if (type == SCE_KERNEL_POWER_TICK_DEFAULT) g_tick_default++;
    else if (type == SCE_KERNEL_POWER_TICK_DISABLE_AUTO_SUSPEND) g_tick_nosuspend++;
    return 0;
}

int main(void) {
    vt_power_init();
    CHECK(g_registered == 1);
    CHECK(vt_power_poll() == VT_POWER_EVENT_NONE);

    /* Clock scaling switches cleanly on state changes without redundant syscalls. */
    vt_power_set_playback_boost(1);
    CHECK(g_arm == 444 && g_bus == 222 && g_gpu == 222 && g_xbar == 166);
    int calls_after_boost = g_clock_calls;
    vt_power_set_playback_boost(1);
    CHECK(g_clock_calls == calls_after_boost);

    vt_power_set_playback_boost(0);
    CHECK(g_arm == 333 && g_bus == 166 && g_gpu == 111 && g_xbar == 111);
    int calls_after_balanced = g_clock_calls;
    vt_power_set_playback_boost(0);
    CHECK(g_clock_calls == calls_after_balanced);

    /* Suspend and resume callbacks surface once per event on the UI thread. */
    g_pending_power_info = SCE_POWER_CB_APP_SUSPEND;
    CHECK((vt_power_poll() & VT_POWER_EVENT_SUSPEND) != 0);
    CHECK(vt_power_poll() == VT_POWER_EVENT_NONE);

    g_pending_power_info = SCE_POWER_CB_APP_RESUME | SCE_POWER_CB_LOW_BATTERY;
    unsigned ev = vt_power_poll();
    CHECK((ev & VT_POWER_EVENT_RESUME) != 0);
    CHECK((ev & VT_POWER_EVENT_LOW_BAT) != 0);

    /* Smart power ticks: idle emits nothing, playback uses DEFAULT, download uses DISABLE_AUTO_SUSPEND. */
    vt_power_keep_awake(0, 0);
    CHECK(g_tick_default == 0 && g_tick_nosuspend == 0);
    vt_power_keep_awake(0, 1);
    CHECK(g_tick_default == 0 && g_tick_nosuspend == 1);
    vt_power_keep_awake(1, 0);
    CHECK(g_tick_default == 1 && g_tick_nosuspend == 1);
    vt_power_keep_awake(1, 1);
    CHECK(g_tick_default == 2 && g_tick_nosuspend == 1);

    /* Shutdown restores balanced clocks and unregisters callback cleanly. */
    vt_power_set_playback_boost(1);
    CHECK(g_arm == 444);
    vt_power_shutdown();
    CHECK(g_arm == 333 && g_bus == 166 && g_gpu == 111 && g_xbar == 111);
    CHECK(g_registered == 0 && g_deleted == 1);

    puts("vita power ok");
    return 0;
}
'''


class VitaPowerTests(unittest.TestCase):
    def test_power_callbacks_clock_scaling_and_smart_wake_ticks(self):
        cc = shutil.which("cc")
        if not cc:
            self.skipTest("Host C compiler required")
        scratch = ROOT / "build/tmp"
        scratch.mkdir(parents=True, exist_ok=True)
        fixture = ROOT / "tests/fixtures/vita_power"
        with tempfile.TemporaryDirectory(dir=scratch) as directory:
            harness = Path(directory) / "harness.c"
            harness.write_text(HARNESS, encoding="utf8")
            executable = Path(directory) / "vita-power-test"
            subprocess.run([cc, "-std=c99", "-Wall", "-Wextra", "-Werror",
                            "-I" + str(fixture), "-I" + str(ROOT / "src"),
                            str(ROOT / "src/paf_ui/vita_power.c"), str(harness),
                            "-o", str(executable)], check=True)
            run = subprocess.run([str(executable)], capture_output=True, text=True, timeout=10)
            self.assertEqual(run.returncode, 0, run.stdout + run.stderr)


if __name__ == "__main__":
    unittest.main()
