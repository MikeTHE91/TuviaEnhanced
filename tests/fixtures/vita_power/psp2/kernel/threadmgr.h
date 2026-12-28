#ifndef VITUBE_TEST_VITA_POWER_THREADMGR_H
#define VITUBE_TEST_VITA_POWER_THREADMGR_H

typedef int SceUID;
typedef int (*SceKernelCallbackFunction)(int notifyId, int notifyCount, int notifyArg, void *common);

SceUID sceKernelCreateCallback(const char *name, unsigned int attr, SceKernelCallbackFunction func, void *common);
int sceKernelDeleteCallback(SceUID cbid);
int sceKernelCheckCallback(void);

#endif
