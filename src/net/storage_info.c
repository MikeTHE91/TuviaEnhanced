/* GPL-3.0-only. Query PS Vita partition storage capacity via sceIoDevctl. */
#include "net/storage_info.h"
#include "log.h"
#include <psp2/io/devctl.h>
#include <stddef.h>
#include <string.h>

enum { VT_IO_DEVCTL_GET_DEV_INFO = 0x3001 };

int vt_storage_info(const char *mount, uint64_t *free_bytes, uint64_t *total_bytes) {
    if (!mount || !mount[0]) return -1;
    SceIoDevInfo info;
    memset(&info, 0, sizeof info);
    vt_io_lock();
    int ret = sceIoDevctl(mount, VT_IO_DEVCTL_GET_DEV_INFO, NULL, 0, &info, sizeof info);
    vt_io_unlock();
    if (ret < 0) return -1;
    if (free_bytes) *free_bytes = info.free_size;
    if (total_bytes) *total_bytes = info.max_size;
    return 0;
}

int vt_storage_has_space(const char *mount, uint64_t needed_bytes) {
    uint64_t free_bytes = 0, total_bytes = 0;
    if (vt_storage_info(mount, &free_bytes, &total_bytes) < 0) return 1;
    if (needed_bytes > UINT64_MAX - VT_STORAGE_DOWNLOAD_MARGIN_BYTES) return 0;
    const uint64_t required = needed_bytes + VT_STORAGE_DOWNLOAD_MARGIN_BYTES;
    if (free_bytes < required) {
        vt_log("storage: %s free=%llu MB required=%llu MB (total=%llu MB)",
               mount, (unsigned long long)(free_bytes / (1024ULL * 1024ULL)),
               (unsigned long long)(required / (1024ULL * 1024ULL)),
               (unsigned long long)(total_bytes / (1024ULL * 1024ULL)));
        return 0;
    }
    return 1;
}
