/*
 * SPDX-License-Identifier: LGPL-2.1-or-later
 * Copyright (C) 2026 Bardia Moshiri <bardia@furilabs.com>
 */

#ifndef NVRAM_H
#define NVRAM_H

#include <stddef.h>
#include <stdint.h>

typedef enum {
    NVRAM_READ_NAME = 1,
    NVRAM_WRITE_NAME = 2,
    NVRAM_READ_LID = 3,
    NVRAM_WRITE_LID = 4,
    NVRAM_ADD_BACKUP = 5,
    NVRAM_RESET_FILE = 6,
    NVRAM_FILE_INFO = 7,
    NVRAM_BACKUP_SPECIAL = 8,
    NVRAM_BACKUP_ALL = 9,
    NVRAM_RESTORE_ALL = 10,
    NVRAM_BACKUP_TO_BIN = 11,
    NVRAM_BACKUP_TO_BIN_EXX = 12,
    NVRAM_BACKUP_TO_BIN_EX = 13
} NvramFunctions;

typedef struct nvram_context NvramContext;

/**
 * Connect to the available NVRAM backend.
 *
 * @return Context on success, NULL on failure
 */
NvramContext *
nvram_init(void);

/**
 * Release the active NVRAM connection.
 *
 * @param ctx Associated service or bridge instance
 */
void
nvram_cleanup(NvramContext *ctx);

/**
 * Read NVRAM data by filename.
 *
 * @param ctx Associated service or bridge instance
 * @param name Requested name
 * @param size Byte length or requested size
 * @param data Input or output data buffer
 * @return 0 on success or a negative errno value
 */
int
nvram_read_name(NvramContext *ctx,
                const char *name,
                uint32_t size,
                char **data);

/**
 * Write NVRAM data by filename.
 *
 * @param ctx Associated service or bridge instance
 * @param name Requested name
 * @param size Byte length or requested size
 * @param data Input or output data buffer
 * @param len Byte length of the input
 * @param result Vendor operation status return location
 * @return 0 on success or a negative errno value
 */
int
nvram_write_name(NvramContext *ctx,
                 const char *name,
                 uint32_t size,
                 const uint8_t *data,
                 size_t len,
                 int8_t *result);

/**
 * Read an NVRAM record by LID.
 *
 * @param ctx Associated service or bridge instance
 * @param lid NVRAM record LID
 * @param record NVRAM record index
 * @param hex Value or return location for hex
 * @param read_size Value or return location for read size
 * @param result Vendor operation status return location
 * @return 0 on success or a negative errno value
 */
int
nvram_read_lid(NvramContext *ctx,
               int32_t lid,
               uint16_t record,
               char **hex,
               int32_t *read_size,
               int8_t *result);

/**
 * Write an NVRAM record by LID.
 *
 * @param ctx Associated service or bridge instance
 * @param lid NVRAM record LID
 * @param record NVRAM record index
 * @param data Input or output data buffer
 * @param len Byte length of the input
 * @param written Value or return location for written
 * @param result Vendor operation status return location
 * @return 0 on success or a negative errno value
 */
int
nvram_write_lid(NvramContext *ctx,
                int32_t lid,
                uint16_t record,
                const uint8_t *data,
                size_t len,
                int32_t *written,
                int8_t *result);

/**
 * Mark an NVRAM LID for backup.
 *
 * @param ctx Associated service or bridge instance
 * @param lid NVRAM record LID
 * @param ok Vendor boolean status return location
 * @return 0 on success or a negative errno value
 */
int
nvram_add_backup(NvramContext *ctx,
                 int32_t lid,
                 bool *ok);

/**
 * Reset an NVRAM LID to its defaults.
 *
 * @param ctx Associated service or bridge instance
 * @param lid NVRAM record LID
 * @param ok Vendor boolean status return location
 * @return 0 on success or a negative errno value
 */
int
nvram_reset_file(NvramContext *ctx,
                 int32_t lid,
                 bool *ok);

/**
 * Read record-size, count, and maximum-LID metadata.
 *
 * @param ctx Associated service or bridge instance
 * @param lid NVRAM record LID
 * @param record_size Record size return location
 * @param count Number of records
 * @param max_lid Value or return location for max lid
 * @return 0 on success or a negative errno value
 */
int
nvram_file_info(NvramContext *ctx,
                int32_t lid,
                int32_t *record_size,
                int32_t *count,
                int32_t *max_lid);

/**
 * Run the vendor special NVRAM backup operation.
 *
 * @param ctx Associated service or bridge instance
 * @param data Input or output data buffer
 * @param len Byte length of the input
 * @param count Number of records
 * @param mode Requested operating mode
 * @param ok Vendor boolean status return location
 * @return 0 on success or a negative errno value
 */
int
nvram_backup_special(NvramContext *ctx,
                     const uint8_t *data,
                     size_t len,
                     uint32_t count,
                     uint32_t mode,
                     bool *ok);

/**
 * Request a complete NVRAM backup.
 *
 * @param ctx Associated service or bridge instance
 * @param ok Vendor boolean status return location
 * @return 0 on success or a negative errno value
 */
int
nvram_backup_all(NvramContext *ctx,
                 bool *ok);

/**
 * Request restoration of the complete NVRAM backup.
 *
 * @param ctx Associated service or bridge instance
 * @param ok Vendor boolean status return location
 * @return 0 on success or a negative errno value
 */
int
nvram_restore_all(NvramContext *ctx,
                  bool *ok);

/**
 * Write the NVRAM backup to the modem binary region.
 *
 * @param ctx Associated service or bridge instance
 * @param ok Vendor boolean status return location
 * @return 0 on success or a negative errno value
 */
int
nvram_backup_to_bin(NvramContext *ctx,
                    bool *ok);

/**
 * Write the NVRAM backup to the binary region with an extended byte payload.
 *
 * @param ctx Associated service or bridge instance
 * @param data Input or output data buffer
 * @param len Byte length of the input
 * @param ok Vendor boolean status return location
 * @return 0 on success or a negative errno value
 */
int
nvram_backup_to_bin_exx(NvramContext *ctx,
                        const uint8_t *data,
                        size_t len,
                        bool *ok);

/**
 * Write the NVRAM backup to the binary region with a numeric flag.
 *
 * @param ctx Associated service or bridge instance
 * @param value Value to write
 * @param ok Vendor boolean status return location
 * @return 0 on success or a negative errno value
 */
int
nvram_backup_to_bin_ex(NvramContext *ctx,
                       uint32_t value,
                       bool *ok);

#endif /* NVRAM_H */
