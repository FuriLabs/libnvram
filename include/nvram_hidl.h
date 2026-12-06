/*
 * SPDX-License-Identifier: LGPL-2.1-or-later
 * Copyright (C) 2026 Bardia Moshiri <bardia@furilabs.com>
 */

#ifndef NVRAM_HIDL_H
#define NVRAM_HIDL_H

#include "nvram.h"
#include <gbinder.h>

/**
 * NVRAM HIDL context containing the Binder connection and interface version.
 */
typedef struct {
    GBinderServiceManager *manager;
    GBinderRemoteObject *remote;
    GBinderClient *client;
    unsigned int version;
} NvramHidlContext;

/**
 * Initialize the NVRAM HIDL interface.
 *
 * @param h NVRAM HIDL context to initialize.
 * @return 0 on success, negative error code on failure.
 */
int
nvram_init_hidl(NvramHidlContext *h);

/**
 * Clean up the NVRAM HIDL interface and release Binder resources.
 *
 * @param h NVRAM HIDL context to clean up.
 */
void
nvram_cleanup_hidl(NvramHidlContext *h);

/**
 * Read an NVRAM file by name.
 *
 * @param h Initialized NVRAM HIDL context.
 * @param name Path of the NVRAM file to read.
 * @param size Number of bytes to read.
 * @param data Output pointer for the returned data.
 * @return 0 on success, negative error code on failure.
 */
int
nvram_read_name_hidl(NvramHidlContext *h,
                     const char *name,
                     uint32_t size,
                     char **data);

/**
 * Write data to an NVRAM file by name.
 *
 * @param h Initialized NVRAM HIDL context.
 * @param name Path of the NVRAM file to write.
 * @param size Number of bytes requested to be written.
 * @param data Buffer containing the data to write.
 * @param len Length of the data buffer in bytes.
 * @param result Output pointer for the vendor operation result.
 * @return 0 on successful transaction, negative error code on failure.
 */
int
nvram_write_name_hidl(NvramHidlContext *h,
                      const char *name,
                      uint32_t size,
                      const uint8_t *data,
                      size_t len,
                      int8_t *result);

/**
 * Read an NVRAM record by logical identifier (LID).
 *
 * @param h Initialized NVRAM HIDL context.
 * @param lid Logical identifier of the NVRAM file.
 * @param record Record index within the NVRAM file.
 * @param hex Output pointer for the returned hexadecimal data.
 * @param read_size Output pointer for the number of bytes read.
 * @param result Output pointer for the vendor operation result.
 * @return 0 on successful transaction, negative error code on failure.
 */
int
nvram_read_lid_hidl(NvramHidlContext *h,
                    int32_t lid,
                    uint16_t record,
                    char **hex,
                    int32_t *read_size,
                    int8_t *result);

/**
 * Write an NVRAM record by logical identifier (LID).
 *
 * @param h Initialized NVRAM HIDL context.
 * @param lid Logical identifier of the NVRAM file.
 * @param record Record index within the NVRAM file.
 * @param data Buffer containing the data to write.
 * @param len Length of the data buffer in bytes.
 * @param written Output pointer for the number of bytes written.
 * @param result Output pointer for the vendor operation result.
 * @return 0 on successful transaction, negative error code on failure.
 */
int
nvram_write_lid_hidl(NvramHidlContext *h,
                     int32_t lid,
                     uint16_t record,
                     const uint8_t *data,
                     size_t len,
                     int32_t *written,
                     int8_t *result);

/**
 * Register an NVRAM file for backup.
 *
 * @param h Initialized NVRAM HIDL context.
 * @param lid Logical identifier of the NVRAM file.
 * @param ok Output pointer indicating whether registration succeeded.
 * @return 0 on successful transaction, negative error code on failure.
 */
int
nvram_add_backup_hidl(NvramHidlContext *h,
                      int32_t lid,
                      bool *ok);

/**
 * Reset an NVRAM file to its default contents.
 *
 * @param h Initialized NVRAM HIDL context.
 * @param lid Logical identifier of the NVRAM file.
 * @param ok Output pointer indicating whether the reset succeeded.
 * @return 0 on successful transaction, negative error code on failure.
 */
int
nvram_reset_file_hidl(NvramHidlContext *h,
                      int32_t lid,
                      bool *ok);

/**
 * Retrieve NVRAM file record and logical identifier information.
 *
 * @param h Initialized NVRAM HIDL context.
 * @param lid Logical identifier of the NVRAM file.
 * @param record_size Output pointer for the record size in bytes.
 * @param count Output pointer for the number of records.
 * @param max_lid Output pointer for the maximum supported logical identifier.
 * @return 0 on success, negative error code on failure.
 */
int
nvram_file_info_hidl(NvramHidlContext *h,
                     int32_t lid,
                     int32_t *record_size,
                     int32_t *count,
                     int32_t *max_lid);

/**
 * Perform a special NVRAM backup operation.
 *
 * @param h Initialized NVRAM HIDL context.
 * @param data Buffer containing vendor-specific backup parameters.
 * @param len Length of the data buffer in bytes.
 * @param count Vendor-specific backup count.
 * @param mode Vendor-specific backup mode.
 * @param ok Output pointer indicating whether the backup succeeded.
 * @return 0 on successful transaction, negative error code on failure.
 */
int
nvram_backup_special_hidl(NvramHidlContext *h,
                          const uint8_t *data,
                          size_t len,
                          uint32_t count,
                          uint32_t mode,
                          bool *ok);

/**
 * Back up all NVRAM data.
 *
 * @param h Initialized NVRAM HIDL context.
 * @param ok Output pointer indicating whether the backup succeeded.
 * @return 0 on successful transaction, negative error code on failure.
 */
int
nvram_backup_all_hidl(NvramHidlContext *h,
                      bool *ok);

/**
 * Restore all NVRAM data from backup.
 *
 * @param h Initialized NVRAM HIDL context.
 * @param ok Output pointer indicating whether the restore succeeded.
 * @return 0 on successful transaction, negative error code on failure.
 */
int
nvram_restore_all_hidl(NvramHidlContext *h,
                       bool *ok);

/**
 * Back up all NVRAM data to the binary backup region.
 *
 * @param h Initialized NVRAM HIDL context.
 * @param ok Output pointer indicating whether the backup succeeded.
 * @return 0 on successful transaction, negative error code on failure.
 */
int
nvram_backup_to_bin_hidl(NvramHidlContext *h,
                         bool *ok);

/**
 * Perform an extended NVRAM backup to the binary backup region
 * using a byte vector.
 *
 * @param h Initialized NVRAM HIDL context.
 * @param data Buffer containing vendor-specific backup parameters.
 * @param len Length of the data buffer in bytes.
 * @param ok Output pointer indicating whether the backup succeeded.
 * @return 0 on successful transaction, negative error code on failure.
 */
int
nvram_backup_to_bin_exx_hidl(NvramHidlContext *h,
                             const uint8_t *data,
                             size_t len,
                             bool *ok);

/**
 * Perform an extended NVRAM backup to the binary backup region
 * using a numeric parameter.
 *
 * @param h Initialized NVRAM HIDL context.
 * @param value Vendor-specific backup parameter.
 * @param ok Output pointer indicating whether the backup succeeded.
 * @return 0 on successful transaction, negative error code on failure.
 */
int
nvram_backup_to_bin_ex_hidl(NvramHidlContext *h,
                            uint32_t value,
                            bool *ok);

#endif /* NVRAM_HIDL_H */
