#ifndef VITUBE_TEST_VITA_POWER_PROCESSMGR_H
#define VITUBE_TEST_VITA_POWER_PROCESSMGR_H

typedef enum SceKernelPowerTickType {
    SCE_KERNEL_POWER_TICK_DEFAULT = 0,
    SCE_KERNEL_POWER_TICK_DISABLE_AUTO_SUSPEND = 1,
} SceKernelPowerTickType;

int sceKernelPowerTick(SceKernelPowerTickType type);

#endif
