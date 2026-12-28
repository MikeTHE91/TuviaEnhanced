/* GPL-3.0-only. Edge-triggered PS Vita hardware button shortcuts. */
#include "paf_ui/vita_input.h"

void vt_input_reset(VtVitaInput *state) {
    if (!state) return;
    state->prev_buttons = 0;
    state->last_action_us = 0;
}

VtInputAction vt_input_step(VtVitaInput *state, VtInputContext context,
                            unsigned buttons, uint64_t now_us) {
    if (!state) return VT_INPUT_NONE;
    const unsigned pressed = buttons & ~state->prev_buttons;
    state->prev_buttons = buttons;
    if (!pressed || context == VT_INPUT_CTX_BLOCKED) return VT_INPUT_NONE;
    if (state->last_action_us && now_us >= state->last_action_us &&
        now_us - state->last_action_us < VT_INPUT_COOLDOWN_US) {
        return VT_INPUT_NONE;
    }

    VtInputAction action = VT_INPUT_NONE;
    switch (context) {
    case VT_INPUT_CTX_WATCH:
        if (pressed & VT_PAD_START) action = VT_INPUT_PLAY_PAUSE;
        else if (pressed & VT_PAD_SELECT) action = VT_INPUT_TOGGLE_FULLSCREEN;
        else if (pressed & VT_PAD_SQUARE) action = VT_INPUT_TOGGLE_CONTROLS;
        else if (pressed & VT_PAD_L) action = VT_INPUT_SEEK_BACK;
        else if (pressed & VT_PAD_R) action = VT_INPUT_SEEK_FORWARD;
        break;
    case VT_INPUT_CTX_SHORTS:
        if (pressed & VT_PAD_START) action = VT_INPUT_PLAY_PAUSE;
        else if (pressed & VT_PAD_SELECT) action = VT_INPUT_SHORTS_ROTATE;
        else if (pressed & VT_PAD_L) action = VT_INPUT_SHORTS_PREV;
        else if (pressed & VT_PAD_R) action = VT_INPUT_SHORTS_NEXT;
        break;
    case VT_INPUT_CTX_HOME_TABS:
    case VT_INPUT_CTX_CHANNEL_TABS:
        if (pressed & VT_PAD_L) action = VT_INPUT_TAB_PREV;
        else if (pressed & VT_PAD_R) action = VT_INPUT_TAB_NEXT;
        break;
    default:
        break;
    }

    if (action != VT_INPUT_NONE) state->last_action_us = now_us;
    return action;
}

uint64_t vt_input_seek_target(uint64_t position_ms, uint64_t duration_ms, int delta_ms) {
    if (delta_ms < 0) {
        const uint64_t back = (uint64_t)(-(int64_t)delta_ms);
        return position_ms > back ? position_ms - back : 0;
    }
    const uint64_t forward = (uint64_t)delta_ms;
    if (duration_ms == 0) return position_ms + forward;
    if (position_ms >= duration_ms || forward >= duration_ms - position_ms) return duration_ms;
    return position_ms + forward;
}

uint64_t vt_input_live_seek_target(uint64_t position_ms, uint64_t start_ms,
                                   uint64_t edge_ms, int delta_ms, int *go_live_edge) {
    if (go_live_edge) *go_live_edge = 0;
    if (edge_ms <= start_ms) {
        if (go_live_edge && delta_ms > 0) *go_live_edge = 1;
        return edge_ms;
    }
    if (position_ms < start_ms) position_ms = start_ms;
    if (position_ms > edge_ms) position_ms = edge_ms;
    if (delta_ms < 0) {
        const uint64_t back = (uint64_t)(-(int64_t)delta_ms);
        return position_ms > start_ms + back ? position_ms - back : start_ms;
    }
    const uint64_t forward = (uint64_t)delta_ms;
    if (forward >= edge_ms - position_ms) {
        if (go_live_edge) *go_live_edge = 1;
        return edge_ms;
    }
    return position_ms + forward;
}
