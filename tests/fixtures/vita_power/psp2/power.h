#ifndef VITUBE_TEST_VITA_POWER_H
#define VITUBE_TEST_VITA_POWER_H

typedef enum ScePowerCallbackType {
    SCE_POWER_CB_AFTER_SYSTEM_RESUME = 0x00000080,
    SCE_POWER_CB_BATTERY_ONLINE      = 0x00000100,
    SCE_POWER_CB_THERMAL_SUSPEND     = 0x00000200,
    SCE_POWER_CB_LOW_BATTERY_SUSPEND = 0x00000400,
    SCE_POWER_CB_LOW_BATTERY         = 0x00000800,
    SCE_POWER_CB_POWER_ONLINE        = 0x00001000,
    SCE_POWER_CB_SYSTEM_SUSPEND      = 0x00010000,
    SCE_POWER_CB_SYSTEM_RESUMING     = 0x00020000,
    SCE_POWER_CB_SYSTEM_RESUME       = 0x00040000,
    SCE_POWER_CB_APP_RESUME          = 0x00200000,
    SCE_POWER_CB_APP_SUSPEND         = 0x00400000,
} ScePowerCallbackType;

int scePowerRegisterCallback(int cbid);
int scePowerUnregisterCallback(int cbid);
int scePowerSetArmClockFrequency(int freq);
int scePowerSetBusClockFrequency(int freq);
int scePowerSetGpuClockFrequency(int freq);
int scePowerSetGpuXbarClockFrequency(int freq);
int scePowerGetArmClockFrequency(void);
int scePowerGetBatteryLifePercent(void);
int scePowerIsBatteryCharging(void);

#endif
