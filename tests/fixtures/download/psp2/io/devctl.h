#ifndef VITUBE_TEST_DOWNLOAD_DEVCTL_H
#define VITUBE_TEST_DOWNLOAD_DEVCTL_H

#include <stddef.h>
#include <stdint.h>

typedef struct SceIoDevInfo {
    uint64_t max_size;
    uint64_t free_size;
    uint32_t cluster_size;
    void *unk;
} SceIoDevInfo;

int sceIoDevctl(const char *dev, unsigned int cmd, void *indata, int inlen,
                void *outdata, int outlen);

#endif
