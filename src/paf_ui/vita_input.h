/* GPL-3.0-only. PS Vita hardware button shortcuts (SceCtrl) for playback and
 * tab navigation. Pure C state machine, free of PAF/psp2 headers for host tests. */
#ifndef VT_PAF_VITA_INPUT_H
#define VT_PAF_VITA_INPUT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
    VT_PAD_L      = 1u << 0,
    VT_PAD_R      = 1u << 1,
    VT_PAD_START  = 1u << 2,
    VT_PAD_SELECT = 1u << 3,
    VT_PAD_SQUARE = 1u << 4,
};

typedef enum {
    VT_INPUT_CTX_BLOCKED = 0,
    VT_INPUT_CTX_HOME_TABS,
    VT_INPUT_CTX_CHANNEL_TABS,
    VT_INPUT_CTX_WATCH,
    VT_INPUT_CTX_SHORTS,
} VtInputContext;

typedef enum {
    VT_INPUT_NONE = 0,
    VT_INPUT_SEEK_BACK,
    VT_INPUT_SEEK_FORWARD,
    VT_INPUT_PLAY_PAUSE,
    VT_INPUT_TOGGLE_FULLSCREEN,
    VT_INPUT_TOGGLE_CONTROLS,
    VT_INPUT_SHORTS_PREV,
    VT_INPUT_SHORTS_NEXT,
    VT_INPUT_SHORTS_ROTATE,
    VT_INPUT_TAB_PREV,
    VT_INPUT_TAB_NEXT,
} VtInputAction;

enum {
    VT_INPUT_SEEK_STEP_MS = 10000,
    VT_INPUT_COOLDOWN_US = 120000,
};

typedef struct {
    unsigned prev_buttons;
    uint64_t last_action_us;
} VtVitaInput;

void vt_input_reset(VtVitaInput *state);

/* Processes one SceCtrl sample and returns at most one edge-triggered shortcut
 * action for the active UI context. Always updates prev_buttons even when
 * blocked so releasing a modal never fires a held button. */
VtInputAction vt_input_step(VtVitaInput *state, VtInputContext context,
                            unsigned buttons, uint64_t now_us);

/* Clamps a relative VOD seek in milliseconds to [0, duration_ms]. */
uint64_t vt_input_seek_target(uint64_t position_ms, uint64_t duration_ms, int delta_ms);

/* Clamps a relative live DVR seek to [start_ms, edge_ms]. Sets *go_live_edge=1
 * when seeking forward reaches or passes the live edge. */
uint64_t vt_input_live_seek_target(uint64_t position_ms, uint64_t start_ms,
                                   uint64_t edge_ms, int delta_ms, int *go_live_edge);

#ifdef __cplusplus
}
#endif

#endif
