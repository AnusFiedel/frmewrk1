#ifndef FRMEWRK_LFS_STORAGE_H
#define FRMEWRK_LFS_STORAGE_H

#include "frmewrk/config.h"

#ifdef __LFS__

#include "lfs.h"
#include "frmewrk/storage.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t read_size;
    uint32_t program_size;
    uint32_t block_size;
    uint32_t block_count;
    uint32_t cache_size;
    uint32_t lookahead_size;
    int32_t block_cycles;
    void *read_buffer;
    void *program_buffer;
    void *lookahead_buffer;
} lfs_storage_config_t;

typedef struct {
    lfs_t filesystem;
    struct lfs_config filesystem_config;
    storage_t *device;
    bool initialized;
    bool mounted;
} lfs_storage_t;

bool lfs_storage_init(lfs_storage_t *volume, storage_t *device,
                      const lfs_storage_config_t *config);
int lfs_storage_format(lfs_storage_t *volume);
int lfs_storage_mount(lfs_storage_t *volume);
int lfs_storage_unmount(lfs_storage_t *volume);
lfs_t *lfs_storage_filesystem(lfs_storage_t *volume);

#endif

#endif
