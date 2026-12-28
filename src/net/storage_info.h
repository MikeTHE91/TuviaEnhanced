/* GPL-3.0-only. Query PS Vita partition storage capacity via sceIoDevctl. */
#ifndef VITUBE_NET_STORAGE_INFO_H
#define VITUBE_NET_STORAGE_INFO_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Safety headroom kept free on ux0: beyond the MP4 size (for sidecar JSON,
 * cover thumbnail, and VitaOS system headroom). */
#define VT_STORAGE_DOWNLOAD_MARGIN_BYTES (16ULL * 1024ULL * 1024ULL)

/* Queries free and total bytes for a Vita mount point (e.g. "ux0:").
 * Acquires vt_io_lock(). Returns 0 on success, -1 if unavailable. */
int vt_storage_info(const char *mount, uint64_t *free_bytes, uint64_t *total_bytes);

/* Returns 1 if `mount` has enough space for `needed_bytes` plus safety margin
 * (or if the storage driver does not report capacity), 0 when definitely full. */
int vt_storage_has_space(const char *mount, uint64_t needed_bytes);

#ifdef __cplusplus
}
#endif

#endif
