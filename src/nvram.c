/*
 * SPDX-License-Identifier: LGPL-2.1-or-later
 * Copyright (C) 2026 Bardia Moshiri <bardia@furilabs.com>
 */

#include "nvram.h"
#include "nvram_hidl.h"

struct nvram_context {
    NvramHidlContext *hidl;
};

NvramContext *
nvram_init(void)
{
    NvramContext *ctx = calloc(1, sizeof(*ctx));
    if (!ctx)
        return NULL;

    ctx->hidl = calloc(1, sizeof(*ctx->hidl));
    if (!ctx->hidl) {
        free(ctx);
        errno = ENOMEM;
        return NULL;
    }

    int status = nvram_init_hidl(ctx->hidl);
    if (status != 0) {
        nvram_cleanup_hidl(ctx->hidl);
        free(ctx->hidl);
        ctx->hidl = NULL;
    }

    if (!ctx->hidl) {
        free(ctx);
        errno = status < 0 ? -status : EIO;
        return NULL;
    }

    return ctx;
}

void
nvram_cleanup(NvramContext *ctx)
{
    if (!ctx)
        return;

    if (ctx->hidl) {
        nvram_cleanup_hidl(ctx->hidl);
        free(ctx->hidl);
    }

    free(ctx);
}

int
nvram_read_name(NvramContext *ctx,
                const char *name,
                uint32_t size,
                char **data)
{
    if (!ctx)
        return -ENOTCONN;

    if (ctx->hidl)
        return nvram_read_name_hidl(ctx->hidl, name, size, data);

    return -EOPNOTSUPP;
}

int
nvram_write_name(NvramContext *ctx,
                 const char *name,
                 uint32_t size,
                 const uint8_t *data,
                 size_t len,
                 int8_t *result)
{
    if (!ctx)
        return -ENOTCONN;

    if (ctx->hidl)
        return nvram_write_name_hidl(ctx->hidl, name, size, data, len, result);

    return -EOPNOTSUPP;
}

int
nvram_read_lid(NvramContext *ctx,
               int32_t lid,
               uint16_t record,
               char **hex,
               int32_t *read_size,
               int8_t *result)
{
    if (!ctx)
        return -ENOTCONN;

    if (ctx->hidl)
        return nvram_read_lid_hidl(ctx->hidl, lid, record, hex, read_size, result);

    return -EOPNOTSUPP;
}

int
nvram_write_lid(NvramContext *ctx,
                int32_t lid,
                uint16_t record,
                const uint8_t *data,
                size_t len,
                int32_t *written,
                int8_t *result)
{
    if (!ctx)
        return -ENOTCONN;

    if (ctx->hidl)
        return nvram_write_lid_hidl(ctx->hidl, lid, record, data, len, written, result);

    return -EOPNOTSUPP;
}

int
nvram_add_backup(NvramContext *ctx,
                 int32_t lid,
                 bool *ok)
{
    if (!ctx)
        return -ENOTCONN;

    if (ctx->hidl)
        return nvram_add_backup_hidl(ctx->hidl, lid, ok);

    return -EOPNOTSUPP;
}

int
nvram_reset_file(NvramContext *ctx,
                 int32_t lid,
                 bool *ok)
{
    if (!ctx)
        return -ENOTCONN;

    if (ctx->hidl)
        return nvram_reset_file_hidl(ctx->hidl, lid, ok);

    return -EOPNOTSUPP;
}

int
nvram_file_info(NvramContext *ctx,
                int32_t lid,
                int32_t *record_size,
                int32_t *count,
                int32_t *max_lid)
{
    if (!ctx)
        return -ENOTCONN;

    if (ctx->hidl)
        return nvram_file_info_hidl(ctx->hidl, lid, record_size, count, max_lid);

    return -EOPNOTSUPP;
}

int
nvram_backup_special(NvramContext *ctx,
                     const uint8_t *data,
                     size_t len,
                     uint32_t count,
                     uint32_t mode,
                     bool *ok)
{
    if (!ctx)
        return -ENOTCONN;

    if (ctx->hidl)
        return nvram_backup_special_hidl(ctx->hidl, data, len, count, mode, ok);

    return -EOPNOTSUPP;
}

int
nvram_backup_all(NvramContext *ctx,
                 bool *ok)
{
    if (!ctx)
        return -ENOTCONN;

    if (ctx->hidl)
        return nvram_backup_all_hidl(ctx->hidl, ok);

    return -EOPNOTSUPP;
}

int
nvram_restore_all(NvramContext *ctx,
                  bool *ok)
{
    if (!ctx)
        return -ENOTCONN;

    if (ctx->hidl)
        return nvram_restore_all_hidl(ctx->hidl, ok);

    return -EOPNOTSUPP;
}

int
nvram_backup_to_bin(NvramContext *ctx,
                    bool *ok)
{
    if (!ctx)
        return -ENOTCONN;

    if (ctx->hidl)
        return nvram_backup_to_bin_hidl(ctx->hidl, ok);

    return -EOPNOTSUPP;
}

int
nvram_backup_to_bin_exx(NvramContext *ctx,
                        const uint8_t *data,
                        size_t len,
                        bool *ok)
{
    if (!ctx)
        return -ENOTCONN;

    if (ctx->hidl)
        return nvram_backup_to_bin_exx_hidl(ctx->hidl, data, len, ok);

    return -EOPNOTSUPP;
}

int
nvram_backup_to_bin_ex(NvramContext *ctx,
                       uint32_t value,
                       bool *ok)
{
    if (!ctx)
        return -ENOTCONN;

    if (ctx->hidl)
        return nvram_backup_to_bin_ex_hidl(ctx->hidl, value, ok);

    return -EOPNOTSUPP;
}
