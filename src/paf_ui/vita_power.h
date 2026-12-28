/* GPL-3.0-only. PS Vita power management: dynamic clock scaling during video
 * playback, suspend/resume callback integration, and smart auto-suspend ticks. */
#ifndef VT_PAF_VITA_POWER_H
#define VT_PAF_VITA_POWER_H

#ifdef __cplusplus
extern "C" {
#endif

enum {
    VT_POWER_EVENT_NONE    = 0,
    VT_POWER_EVENT_SUSPEND = 1u << 0,
    VT_POWER_EVENT_RESUME  = 1u << 1,
    VT_POWER_EVENT_LOW_BAT = 1u << 2,
};

/* Registers the ScePower suspend/resume callback on the calling (UI) thread. */
void vt_power_init(void);

/* Restores balanced clocks and unregisters the power callback. */
void vt_power_shutdown(void);

/* Dispatches pending Vita kernel callbacks on the UI thread and returns any
 * VT_POWER_EVENT_* flags observed since the previous poll. */
unsigned vt_power_poll(void);

/* Scales ARM/Bus/GPU/Xbar clocks up (444/222/222/166 MHz) during active video
 * playback and restores balanced clocks (333/166/111/111 MHz) when idle. */
void vt_power_set_playback_boost(int active);

/* Prevents sleep while video is actively playing (full wake tick) or while an
 * offline MP4 download is running (keeps system awake while allowing dim). */
void vt_power_keep_awake(int playing_video, int downloading);

#ifdef __cplusplus
}
#endif

#endif
