#include "frmewrk/lfs_storage.h"

#ifdef __LFS__

#include <stddef.h>

static bool block_range_valid(const lfs_storage_t *volume,
                              lfs_block_t block, lfs_off_t offset,
                              lfs_size_t size)
{
    return volume != NULL && volume->device != NULL &&
        block < volume->filesystem_config.block_count &&
        offset <= volume->filesystem_config.block_size &&
        size <= volume->filesystem_config.block_size - offset;
}

static int lfs_storage_read_callback(const struct lfs_config *config,
                                     lfs_block_t block, lfs_off_t offset,
                                     void *buffer, lfs_size_t size)
{
    lfs_storage_t *volume = config == NULL ? NULL : config->context;
    if (!block_range_valid(volume, block, offset, size) ||
        (size != 0u && buffer == NULL)) {
        return LFS_ERR_INVAL;
    }

    const uint32_t absolute_offset =
        (uint32_t)block * volume->filesystem_config.block_size + offset;
    return storage_read(volume->device, absolute_offset, buffer, size)
        ? 0 : LFS_ERR_IO;
}

static int lfs_storage_program_callback(const struct lfs_config *config,
                                        lfs_block_t block, lfs_off_t offset,
                                        const void *buffer, lfs_size_t size)
{
    lfs_storage_t *volume = config == NULL ? NULL : config->context;
    if (!block_range_valid(volume, block, offset, size) ||
        (size != 0u && buffer == NULL) ||
        offset % volume->filesystem_config.prog_size != 0u ||
        size % volume->filesystem_config.prog_size != 0u) {
        return LFS_ERR_INVAL;
    }

    const uint32_t absolute_offset =
        (uint32_t)block * volume->filesystem_config.block_size + offset;
    return storage_write(volume->device, absolute_offset, buffer, size)
        ? 0 : LFS_ERR_IO;
}

static int lfs_storage_erase_callback(const struct lfs_config *config,
                                      lfs_block_t block)
{
    lfs_storage_t *volume = config == NULL ? NULL : config->context;
    if (volume == NULL || volume->device == NULL ||
        block >= volume->filesystem_config.block_count) {
        return LFS_ERR_INVAL;
    }

    const uint32_t offset =
        (uint32_t)block * volume->filesystem_config.block_size;
    return storage_erase(volume->device, offset,
                         volume->filesystem_config.block_size)
        ? 0 : LFS_ERR_IO;
}

static int lfs_storage_sync_callback(const struct lfs_config *config)
{
    lfs_storage_t *volume = config == NULL ? NULL : config->context;
    return volume != NULL && storage_sync(volume->device) ? 0 : LFS_ERR_IO;
}

bool lfs_storage_init(lfs_storage_t *volume, storage_t *device,
                      const lfs_storage_config_t *config)
{
    if (volume == NULL) {
        return false;
    }
    volume->initialized = false;
    volume->mounted = false;
    if (device == NULL || !device->initialized ||
        device->config.erase == NULL || config == NULL ||
        config->read_size == 0u || config->program_size == 0u ||
        config->block_size == 0u || config->block_count == 0u ||
        config->cache_size == 0u || config->lookahead_size == 0u ||
        config->block_cycles == 0 ||
        config->block_size % config->cache_size != 0u ||
        config->cache_size % config->read_size != 0u ||
        config->cache_size % config->program_size != 0u ||
        config->lookahead_size % 8u != 0u ||
        config->program_size % device->config.write_alignment != 0u ||
        config->block_size % device->config.erase_size != 0u ||
        config->block_count > device->config.capacity / config->block_size ||
        config->block_cycles < -1 ||
        config->read_buffer == NULL || config->program_buffer == NULL ||
        config->lookahead_buffer == NULL) {
        return false;
    }

    volume->device = device;
    volume->filesystem_config = (struct lfs_config) {
        .context = volume,
        .read = lfs_storage_read_callback,
        .prog = lfs_storage_program_callback,
        .erase = lfs_storage_erase_callback,
        .sync = lfs_storage_sync_callback,
        .read_size = config->read_size,
        .prog_size = config->program_size,
        .block_size = config->block_size,
        .block_count = config->block_count,
        .block_cycles = config->block_cycles,
        .cache_size = config->cache_size,
        .lookahead_size = config->lookahead_size,
        .read_buffer = config->read_buffer,
        .prog_buffer = config->program_buffer,
        .lookahead_buffer = config->lookahead_buffer
    };
    volume->initialized = true;
    return true;
}

int lfs_storage_format(lfs_storage_t *volume)
{
    if (volume == NULL || !volume->initialized || volume->mounted) {
        return LFS_ERR_INVAL;
    }
    return lfs_format(&volume->filesystem, &volume->filesystem_config);
}

int lfs_storage_mount(lfs_storage_t *volume)
{
    if (volume == NULL || !volume->initialized || volume->mounted) {
        return LFS_ERR_INVAL;
    }
    const int result =
        lfs_mount(&volume->filesystem, &volume->filesystem_config);
    if (result == 0) {
        volume->mounted = true;
    }
    return result;
}

int lfs_storage_unmount(lfs_storage_t *volume)
{
    if (volume == NULL || !volume->initialized || !volume->mounted) {
        return LFS_ERR_INVAL;
    }
    const int result = lfs_unmount(&volume->filesystem);
    if (result == 0) {
        volume->mounted = false;
    }
    return result;
}

lfs_t *lfs_storage_filesystem(lfs_storage_t *volume)
{
    if (volume == NULL || !volume->initialized || !volume->mounted) {
        return NULL;
    }
    return &volume->filesystem;
}

#endif
