"""Unit tests for PS Vita hardware button shortcuts (SceCtrl adapter)."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]

HARNESS = r'''
#include "paf_ui/vita_input.h"
#include <stdio.h>
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); return 1; } } while (0)

int main(void) {
    VtVitaInput in;
    vt_input_reset(&in);
    uint64_t t = 1000000;

    /* Watch context: edge detection and held-button suppression. */
    CHECK(vt_input_step(&in, VT_INPUT_CTX_WATCH, VT_PAD_START, t) == VT_INPUT_PLAY_PAUSE);
    t += 200000;
    CHECK(vt_input_step(&in, VT_INPUT_CTX_WATCH, VT_PAD_START, t) == VT_INPUT_NONE);
    t += 200000;
    CHECK(vt_input_step(&in, VT_INPUT_CTX_WATCH, 0, t) == VT_INPUT_NONE);

    /* Cooldown suppresses bounce within VT_INPUT_COOLDOWN_US. */
    t += 200000;
    CHECK(vt_input_step(&in, VT_INPUT_CTX_WATCH, VT_PAD_R, t) == VT_INPUT_SEEK_FORWARD);
    CHECK(vt_input_step(&in, VT_INPUT_CTX_WATCH, 0, t + 10000) == VT_INPUT_NONE);
    CHECK(vt_input_step(&in, VT_INPUT_CTX_WATCH, VT_PAD_L, t + 50000) == VT_INPUT_NONE);
    CHECK(vt_input_step(&in, VT_INPUT_CTX_WATCH, 0, t + 60000) == VT_INPUT_NONE);
    CHECK(vt_input_step(&in, VT_INPUT_CTX_WATCH, VT_PAD_L, t + 200000) == VT_INPUT_SEEK_BACK);

    /* SELECT toggles fullscreen, SQUARE toggles controls overlay. */
    t += 500000;
    CHECK(vt_input_step(&in, VT_INPUT_CTX_WATCH, 0, t) == VT_INPUT_NONE);
    CHECK(vt_input_step(&in, VT_INPUT_CTX_WATCH, VT_PAD_SELECT, t + 200000) == VT_INPUT_TOGGLE_FULLSCREEN);
    CHECK(vt_input_step(&in, VT_INPUT_CTX_WATCH, 0, t + 250000) == VT_INPUT_NONE);
    CHECK(vt_input_step(&in, VT_INPUT_CTX_WATCH, VT_PAD_SQUARE, t + 400000) == VT_INPUT_TOGGLE_CONTROLS);

    /* Blocked context swallows presses and prevents phantom fires after unblocking. */
    t += 1000000;
    CHECK(vt_input_step(&in, VT_INPUT_CTX_BLOCKED, VT_PAD_SELECT, t) == VT_INPUT_NONE);
    CHECK(vt_input_step(&in, VT_INPUT_CTX_WATCH, VT_PAD_SELECT, t + 200000) == VT_INPUT_NONE);
    CHECK(vt_input_step(&in, VT_INPUT_CTX_WATCH, 0, t + 250000) == VT_INPUT_NONE);

    /* Shorts context maps L/R/START/SELECT cleanly and ignores SQUARE. */
    t += 1000000;
    CHECK(vt_input_step(&in, VT_INPUT_CTX_SHORTS, VT_PAD_L, t) == VT_INPUT_SHORTS_PREV);
    CHECK(vt_input_step(&in, VT_INPUT_CTX_SHORTS, 0, t + 50000) == VT_INPUT_NONE);
    CHECK(vt_input_step(&in, VT_INPUT_CTX_SHORTS, VT_PAD_R, t + 200000) == VT_INPUT_SHORTS_NEXT);
    CHECK(vt_input_step(&in, VT_INPUT_CTX_SHORTS, 0, t + 250000) == VT_INPUT_NONE);
    CHECK(vt_input_step(&in, VT_INPUT_CTX_SHORTS, VT_PAD_START, t + 400000) == VT_INPUT_PLAY_PAUSE);
    CHECK(vt_input_step(&in, VT_INPUT_CTX_SHORTS, 0, t + 450000) == VT_INPUT_NONE);
    CHECK(vt_input_step(&in, VT_INPUT_CTX_SHORTS, VT_PAD_SELECT, t + 600000) == VT_INPUT_SHORTS_ROTATE);
    CHECK(vt_input_step(&in, VT_INPUT_CTX_SHORTS, 0, t + 650000) == VT_INPUT_NONE);
    CHECK(vt_input_step(&in, VT_INPUT_CTX_SHORTS, VT_PAD_SQUARE, t + 800000) == VT_INPUT_NONE);

    /* Home and channel tabs map L/R only. */
    t += 1500000;
    CHECK(vt_input_step(&in, VT_INPUT_CTX_HOME_TABS, VT_PAD_L, t) == VT_INPUT_TAB_PREV);
    CHECK(vt_input_step(&in, VT_INPUT_CTX_HOME_TABS, 0, t + 50000) == VT_INPUT_NONE);
    CHECK(vt_input_step(&in, VT_INPUT_CTX_CHANNEL_TABS, VT_PAD_R, t + 200000) == VT_INPUT_TAB_NEXT);
    CHECK(vt_input_step(&in, VT_INPUT_CTX_HOME_TABS, 0, t + 250000) == VT_INPUT_NONE);
    CHECK(vt_input_step(&in, VT_INPUT_CTX_HOME_TABS, VT_PAD_START, t + 400000) == VT_INPUT_NONE);

    /* VOD seek target clamping. */
    CHECK(vt_input_seek_target(5000, 60000, -10000) == 0);
    CHECK(vt_input_seek_target(25000, 60000, -10000) == 15000);
    CHECK(vt_input_seek_target(55000, 60000, 10000) == 60000);
    CHECK(vt_input_seek_target(25000, 60000, 10000) == 35000);

    /* Live DVR seek target clamping and edge detection. */
    int live_edge = 0;
    CHECK(vt_input_live_seek_target(105000, 100000, 200000, -10000, &live_edge) == 100000);
    CHECK(live_edge == 0);
    CHECK(vt_input_live_seek_target(195000, 100000, 200000, 10000, &live_edge) == 200000);
    CHECK(live_edge == 1);
    CHECK(vt_input_live_seek_target(150000, 100000, 200000, 10000, &live_edge) == 160000);
    CHECK(live_edge == 0);

    puts("vita input ok");
    return 0;
}
'''


class VitaInputTests(unittest.TestCase):
    def test_controller_shortcuts_and_seek_clamping(self):
        cc = shutil.which("cc")
        if not cc:
            self.skipTest("Host C compiler required")
        scratch = ROOT / "build/tmp"
        scratch.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(dir=scratch) as directory:
            harness = Path(directory) / "harness.c"
            harness.write_text(HARNESS, encoding="utf8")
            executable = Path(directory) / "vita-input-test"
            subprocess.run([cc, "-std=c99", "-Wall", "-Wextra", "-Werror",
                            "-I" + str(ROOT / "src"),
                            str(ROOT / "src/paf_ui/vita_input.c"), str(harness),
                            "-o", str(executable)], check=True)
            run = subprocess.run([str(executable)], capture_output=True, text=True, timeout=10)
            self.assertEqual(run.returncode, 0, run.stdout + run.stderr)


if __name__ == "__main__":
    unittest.main()
