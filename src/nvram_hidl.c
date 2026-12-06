/*
 * SPDX-License-Identifier: LGPL-2.1-or-later
 * Copyright (C) 2026 Bardia Moshiri <bardia@furilabs.com>
 */

#include "nvram_hidl.h"

#define NVRAM_SERVICE_V10 "vendor.mediatek.hardware.nvram@1.0::INvram/default"
#define NVRAM_SERVICE_V11 "vendor.mediatek.hardware.nvram@1.1::INvram/default"
#define NVRAM_V10 "vendor.mediatek.hardware.nvram@1.0::INvram"
#define NVRAM_V11 "vendor.mediatek.hardware.nvram@1.1::INvram"

int
nvram_init_hidl(NvramHidlContext *h)
{
    GBinderServiceManager *manager;
    GBinderRemoteObject *object;
    GBinderRemoteObject *remote;
    GBinderClient *client;
    const GBinderClientIfaceInfo interfaces[] = {
        {
            NVRAM_V10, 2
        }, {
            NVRAM_V11, 13
        }
    };
    int status = 0;
    bool v11 = true;

    if (h == NULL)
        return -EINVAL;

    memset(h, 0, sizeof(*h));
    manager = gbinder_servicemanager_new("/dev/hwbinder");

    if (manager == NULL)
        return -ENODEV;

    object = gbinder_servicemanager_get_service_sync(manager, NVRAM_SERVICE_V11, &status);

    if (object == NULL || status < 0) {
        v11 = false;
        status = 0;
        object = gbinder_servicemanager_get_service_sync(manager, NVRAM_SERVICE_V10, &status);
    }

    if (object == NULL || status < 0) {
        gbinder_servicemanager_unref(manager);
        return status < 0 ? status : -ENOENT;
    }

    remote = gbinder_remote_object_ref(object);
    client = gbinder_client_new2(remote, interfaces, v11 ? G_N_ELEMENTS(interfaces) : 1);

    if (client == NULL) {
        gbinder_remote_object_unref(remote);
        gbinder_servicemanager_unref(manager);
        return -ENOMEM;
    }

    h->manager = manager;
    h->remote = remote;
    h->client = client;
    h->version = v11 ? 11 : 10;
    return 0;
}

void
nvram_cleanup_hidl(NvramHidlContext *h)
{
    if (h == NULL)
        return;

    if (h->client != NULL)
        gbinder_client_unref(h->client);
    if (h->remote != NULL)
        gbinder_remote_object_unref(h->remote);
    if (h->manager != NULL)
        gbinder_servicemanager_unref(h->manager);
    memset(h, 0, sizeof(*h));
}

int
nvram_read_name_hidl(NvramHidlContext *h,
                     const char *name,
                     uint32_t size,
                     char **data)
{
    GBinderWriter writer;
    GBinderReader reader;
    gint32 hidl_status;
    GBinderLocalRequest *request;
    GBinderRemoteReply *reply;
    int status = 0;

    if (name == NULL || data == NULL)
        return -EINVAL;
    *data = NULL;

    if (h == NULL || h->client == NULL)
        return -ENOTCONN;

    request = gbinder_client_new_request2(h->client, NVRAM_READ_NAME);

    if (request == NULL)
        return -ENOTCONN;

    gbinder_local_request_init_writer(request, &writer);
    gbinder_writer_append_hidl_string_copy(&writer, name);
    gbinder_writer_append_int32(&writer, size);

    reply = gbinder_client_transact_sync_reply(h->client, NVRAM_READ_NAME, request, &status);
    gbinder_local_request_unref(request);

    g_debug("NVRAM HIDL reply=%s", reply ? "present" : "missing");
    if (status != 0 || reply == NULL) {
        if (reply != NULL)
            gbinder_remote_reply_unref(reply);
        return status < 0 ? status : -EIO;
    }

    gbinder_remote_reply_init_reader(reply, &reader);
    if (!gbinder_reader_read_int32(&reader, &hidl_status)) {
        g_debug("NVRAM HIDL missing HIDL status");
        gbinder_remote_reply_unref(reply);
        return -EPROTO;
    }

    g_debug("NVRAM HIDL hidl_status=%d", hidl_status);
    if (hidl_status != 0) {
        gbinder_remote_reply_unref(reply);
        return -EIO;
    }
    *data = gbinder_reader_read_hidl_string(&reader);
    gbinder_remote_reply_unref(reply);
    return *data != NULL ? 0 : -EPROTO;
}

int
nvram_write_name_hidl(NvramHidlContext *h,
                      const char *name,
                      uint32_t size,
                      const uint8_t *data,
                      size_t len,
                      int8_t *result)
{
    GBinderWriter writer;
    GBinderReader reader;
    gint32 hidl_status;
    GBinderLocalRequest *request;
    GBinderRemoteReply *reply;
    gint8 value = 0;
    gboolean parsed;
    int status = 0;

    if (name == NULL || result == NULL || (data == NULL && len != 0) || len > UINT_MAX)
        return -EINVAL;

    if (h == NULL || h->client == NULL)
        return -ENOTCONN;

    request = gbinder_client_new_request2(h->client, NVRAM_WRITE_NAME);

    if (request == NULL)
        return -ENOTCONN;

    gbinder_local_request_init_writer(request, &writer);
    gbinder_writer_append_hidl_string_copy(&writer, name);
    gbinder_writer_append_int32(&writer, size);
    gbinder_writer_append_hidl_vec(&writer, data, (guint) len, 1);

    reply = gbinder_client_transact_sync_reply(h->client, NVRAM_WRITE_NAME, request, &status);
    gbinder_local_request_unref(request);

    g_debug("NVRAM HIDL reply=%s", reply ? "present" : "missing");
    if (status != 0 || reply == NULL) {
        if (reply != NULL)
            gbinder_remote_reply_unref(reply);
        return status < 0 ? status : -EIO;
    }

    gbinder_remote_reply_init_reader(reply, &reader);
    if (!gbinder_reader_read_int32(&reader, &hidl_status)) {
        g_debug("NVRAM HIDL missing HIDL status");
        gbinder_remote_reply_unref(reply);
        return -EPROTO;
    }

    g_debug("NVRAM HIDL hidl_status=%d", hidl_status);
    if (hidl_status != 0) {
        gbinder_remote_reply_unref(reply);
        return -EIO;
    }
    parsed = gbinder_reader_read_int8(&reader, &value);
    gbinder_remote_reply_unref(reply);

    if (!parsed)
        return -EPROTO;
    *result = value;
    return 0;
}

int
nvram_read_lid_hidl(NvramHidlContext *h,
                    int32_t lid,
                    uint16_t record,
                    char **hex,
                    int32_t *read_size,
                    int8_t *result)
{
    GBinderWriter writer;
    GBinderReader reader;
    gint32 hidl_status;
    GBinderLocalRequest *request;
    GBinderRemoteReply *reply;
    char *value;
    gint32 bytes = 0;
    gint8 rc = 0;
    gboolean valid;
    int status = 0;

    if (hex == NULL || read_size == NULL || result == NULL)
        return -EINVAL;

    *hex = NULL;

    if (h == NULL || h->client == NULL)
        return -ENOTCONN;
    if (h->version < 11)
        return -EOPNOTSUPP;

    request = gbinder_client_new_request2(h->client, NVRAM_READ_LID);

    if (request == NULL)
        return -ENOTCONN;

    gbinder_local_request_init_writer(request, &writer);
    gbinder_writer_append_int32(&writer, (uint32_t)lid);
    gbinder_writer_append_int16(&writer, record);

    reply = gbinder_client_transact_sync_reply(h->client, NVRAM_READ_LID, request, &status);
    gbinder_local_request_unref(request);

    g_debug("NVRAM HIDL reply=%s", reply ? "present" : "missing");
    if (status != 0 || reply == NULL) {
        if (reply != NULL)
            gbinder_remote_reply_unref(reply);
        return status < 0 ? status : -EIO;
    }

    gbinder_remote_reply_init_reader(reply, &reader);
    if (!gbinder_reader_read_int32(&reader, &hidl_status)) {
        g_debug("NVRAM HIDL missing HIDL status");
        gbinder_remote_reply_unref(reply);
        return -EPROTO;
    }

    g_debug("NVRAM HIDL hidl_status=%d", hidl_status);
    if (hidl_status != 0) {
        gbinder_remote_reply_unref(reply);
        return -EIO;
    }
    value = gbinder_reader_read_hidl_string(&reader);
    valid = value != NULL && gbinder_reader_read_int32(&reader, &bytes) && gbinder_reader_read_int8(&reader, &rc);
    gbinder_remote_reply_unref(reply);

    if (!valid) {
        g_free(value);
        return -EPROTO;
    }

    *hex = value;
    *read_size = bytes;
    *result = rc;
    return 0;
}

int
nvram_write_lid_hidl(NvramHidlContext *h,
                     int32_t lid,
                     uint16_t record,
                     const uint8_t *data,
                     size_t len,
                     int32_t *written,
                     int8_t *result)
{
    GBinderWriter writer;
    GBinderReader reader;
    gint32 hidl_status;
    GBinderLocalRequest *request;
    GBinderRemoteReply *reply;
    gint32 count = 0;
    gint8 rc = 0;
    gboolean valid;
    int status = 0;

    if (written == NULL || result == NULL || (data == NULL && len != 0) || len > UINT_MAX)
        return -EINVAL;

    if (h == NULL || h->client == NULL)
        return -ENOTCONN;
    if (h->version < 11)
        return -EOPNOTSUPP;

    request = gbinder_client_new_request2(h->client, NVRAM_WRITE_LID);

    if (request == NULL)
        return -ENOTCONN;

    gbinder_local_request_init_writer(request, &writer);
    gbinder_writer_append_int32(&writer, (uint32_t)lid);
    gbinder_writer_append_int16(&writer, record);
    gbinder_writer_append_hidl_vec(&writer, data, (guint)len, 1);

    reply = gbinder_client_transact_sync_reply(h->client, NVRAM_WRITE_LID, request, &status);
    gbinder_local_request_unref(request);

    g_debug("NVRAM HIDL reply=%s", reply ? "present" : "missing");
    if (status != 0 || reply == NULL) {
        if (reply != NULL)
            gbinder_remote_reply_unref(reply);
        return status < 0 ? status : -EIO;
    }

    gbinder_remote_reply_init_reader(reply, &reader);
    if (!gbinder_reader_read_int32(&reader, &hidl_status)) {
        g_debug("NVRAM HIDL missing HIDL status");
        gbinder_remote_reply_unref(reply);
        return -EPROTO;
    }

    g_debug("NVRAM HIDL hidl_status=%d", hidl_status);
    if (hidl_status != 0) {
        gbinder_remote_reply_unref(reply);
        return -EIO;
    }
    valid = gbinder_reader_read_int32(&reader, &count) && gbinder_reader_read_int8(&reader, &rc);
    gbinder_remote_reply_unref(reply);

    if (!valid)
        return -EPROTO;

    *written = count;
    *result = rc;
    return 0;
}

int
nvram_add_backup_hidl(NvramHidlContext *h,
                      int32_t lid,
                      bool *ok)
{
    GBinderWriter writer;
    GBinderReader reader;
    gint32 hidl_status;
    GBinderLocalRequest *request;
    GBinderRemoteReply *reply;
    gboolean success = FALSE;
    gboolean parsed;
    int status = 0;

    if (ok == NULL)
        return -EINVAL;

    if (h == NULL || h->client == NULL)
        return -ENOTCONN;
    if (h->version < 11)
        return -EOPNOTSUPP;

    request = gbinder_client_new_request2(h->client, NVRAM_ADD_BACKUP);

    if (request == NULL)
        return -ENOTCONN;

    gbinder_local_request_init_writer(request, &writer);
    gbinder_writer_append_int32(&writer, (uint32_t)lid);

    reply = gbinder_client_transact_sync_reply(h->client, NVRAM_ADD_BACKUP, request, &status);
    gbinder_local_request_unref(request);

    g_debug("NVRAM HIDL reply=%s", reply ? "present" : "missing");
    if (status != 0 || reply == NULL) {
        if (reply != NULL)
            gbinder_remote_reply_unref(reply);
        return status < 0 ? status : -EIO;
    }

    gbinder_remote_reply_init_reader(reply, &reader);
    if (!gbinder_reader_read_int32(&reader, &hidl_status)) {
        g_debug("NVRAM HIDL missing HIDL status");
        gbinder_remote_reply_unref(reply);
        return -EPROTO;
    }

    g_debug("NVRAM HIDL hidl_status=%d", hidl_status);
    if (hidl_status != 0) {
        gbinder_remote_reply_unref(reply);
        return -EIO;
    }
    parsed = gbinder_reader_read_bool(&reader, &success);
    gbinder_remote_reply_unref(reply);

    if (!parsed) {
        g_debug("NVRAM HIDL missing boolean result");
        return -EPROTO;
    }

    g_debug("NVRAM HIDL result=%s", success ? "true" : "false");
    *ok = success;
    return 0;
}

int
nvram_reset_file_hidl(NvramHidlContext *h,
                      int32_t lid,
                      bool *ok)
{
    GBinderWriter writer;
    GBinderReader reader;
    gint32 hidl_status;
    GBinderLocalRequest *request;
    GBinderRemoteReply *reply;
    gboolean success = FALSE;
    gboolean parsed;
    int status = 0;

    if (ok == NULL)
        return -EINVAL;

    if (h == NULL || h->client == NULL)
        return -ENOTCONN;
    if (h->version < 11)
        return -EOPNOTSUPP;

    request = gbinder_client_new_request2(h->client, NVRAM_RESET_FILE);

    if (request == NULL)
        return -ENOTCONN;

    gbinder_local_request_init_writer(request, &writer);
    gbinder_writer_append_int32(&writer, (uint32_t)lid);

    reply = gbinder_client_transact_sync_reply(h->client, NVRAM_RESET_FILE, request, &status);
    gbinder_local_request_unref(request);

    g_debug("NVRAM HIDL reply=%s", reply ? "present" : "missing");
    if (status != 0 || reply == NULL) {
        if (reply != NULL)
            gbinder_remote_reply_unref(reply);
        return status < 0 ? status : -EIO;
    }

    gbinder_remote_reply_init_reader(reply, &reader);
    if (!gbinder_reader_read_int32(&reader, &hidl_status)) {
        g_debug("NVRAM HIDL missing HIDL status");
        gbinder_remote_reply_unref(reply);
        return -EPROTO;
    }

    g_debug("NVRAM HIDL hidl_status=%d", hidl_status);
    if (hidl_status != 0) {
        gbinder_remote_reply_unref(reply);
        return -EIO;
    }
    parsed = gbinder_reader_read_bool(&reader, &success);
    gbinder_remote_reply_unref(reply);

    if (!parsed) {
        g_debug("NVRAM HIDL missing boolean result");
        return -EPROTO;
    }

    g_debug("NVRAM HIDL result=%s", success ? "true" : "false");
    *ok = success;
    return 0;
}

int
nvram_file_info_hidl(NvramHidlContext *h,
                     int32_t lid,
                     int32_t *record_size,
                     int32_t *count,
                     int32_t *max_lid)
{
    GBinderWriter writer;
    GBinderReader reader;
    gint32 hidl_status;
    GBinderLocalRequest *request;
    GBinderRemoteReply *reply;
    gint32 size;
    gint32 number;
    gint32 maximum;
    gboolean valid;
    int status = 0;

    if (record_size == NULL || count == NULL || max_lid == NULL)
        return -EINVAL;

    if (h == NULL || h->client == NULL)
        return -ENOTCONN;
    if (h->version < 11)
        return -EOPNOTSUPP;

    request = gbinder_client_new_request2(h->client, NVRAM_FILE_INFO);

    if (request == NULL)
        return -ENOTCONN;

    gbinder_local_request_init_writer(request, &writer);
    gbinder_writer_append_int32(&writer, (uint32_t)lid);

    reply = gbinder_client_transact_sync_reply(h->client, NVRAM_FILE_INFO, request, &status);
    gbinder_local_request_unref(request);

    g_debug("NVRAM HIDL reply=%s", reply ? "present" : "missing");
    if (status != 0 || reply == NULL) {
        if (reply != NULL)
            gbinder_remote_reply_unref(reply);
        return status < 0 ? status : -EIO;
    }

    gbinder_remote_reply_init_reader(reply, &reader);
    if (!gbinder_reader_read_int32(&reader, &hidl_status)) {
        g_debug("NVRAM HIDL missing HIDL status");
        gbinder_remote_reply_unref(reply);
        return -EPROTO;
    }

    g_debug("NVRAM HIDL hidl_status=%d", hidl_status);
    if (hidl_status != 0) {
        gbinder_remote_reply_unref(reply);
        return -EIO;
    }
    valid = gbinder_reader_read_int32(&reader, &size) && gbinder_reader_read_int32(&reader, &number) &&
            gbinder_reader_read_int32(&reader, &maximum);
    gbinder_remote_reply_unref(reply);

    if (!valid)
        return -EPROTO;
    *record_size = size;
    *count = number;
    *max_lid = maximum;
    return 0;
}

int
nvram_backup_special_hidl(NvramHidlContext *h,
                          const uint8_t *data,
                          size_t len,
                          uint32_t count,
                          uint32_t mode,
                          bool *ok)
{
    GBinderWriter writer;
    GBinderReader reader;
    gint32 hidl_status;
    GBinderLocalRequest *request;
    GBinderRemoteReply *reply;
    gboolean success = FALSE;
    gboolean parsed;
    int status = 0;

    if (ok == NULL || (data == NULL && len != 0) || len > UINT_MAX)
        return -EINVAL;

    if (h == NULL || h->client == NULL)
        return -ENOTCONN;
    if (h->version < 11)
        return -EOPNOTSUPP;

    request = gbinder_client_new_request2(h->client, NVRAM_BACKUP_SPECIAL);

    if (request == NULL)
        return -ENOTCONN;

    gbinder_local_request_init_writer(request, &writer);
    gbinder_writer_append_hidl_vec(&writer, data, (guint)len, 1);
    gbinder_writer_append_int32(&writer, count);
    gbinder_writer_append_int32(&writer, mode);

    reply = gbinder_client_transact_sync_reply(h->client, NVRAM_BACKUP_SPECIAL, request, &status);
    gbinder_local_request_unref(request);

    g_debug("NVRAM HIDL reply=%s", reply ? "present" : "missing");
    if (status != 0 || reply == NULL) {
        if (reply != NULL)
            gbinder_remote_reply_unref(reply);
        return status < 0 ? status : -EIO;
    }

    gbinder_remote_reply_init_reader(reply, &reader);
    if (!gbinder_reader_read_int32(&reader, &hidl_status)) {
        g_debug("NVRAM HIDL missing HIDL status");
        gbinder_remote_reply_unref(reply);
        return -EPROTO;
    }

    g_debug("NVRAM HIDL hidl_status=%d", hidl_status);
    if (hidl_status != 0) {
        gbinder_remote_reply_unref(reply);
        return -EIO;
    }
    parsed = gbinder_reader_read_bool(&reader, &success);
    gbinder_remote_reply_unref(reply);

    if (!parsed) {
        g_debug("NVRAM HIDL missing boolean result");
        return -EPROTO;
    }

    g_debug("NVRAM HIDL result=%s", success ? "true" : "false");
    *ok = success;
    return 0;
}

int
nvram_backup_all_hidl(NvramHidlContext *h,
                      bool *ok)
{
    GBinderWriter writer;
    GBinderReader reader;
    gint32 hidl_status;
    GBinderLocalRequest *request;
    GBinderRemoteReply *reply;
    gboolean success = FALSE;
    gboolean parsed;
    int status = 0;

    if (ok == NULL)
        return -EINVAL;

    if (h == NULL || h->client == NULL)
        return -ENOTCONN;
    if (h->version < 11)
        return -EOPNOTSUPP;

    request = gbinder_client_new_request2(h->client, NVRAM_BACKUP_ALL);

    if (request == NULL)
        return -ENOTCONN;

    gbinder_local_request_init_writer(request, &writer);

    reply = gbinder_client_transact_sync_reply(h->client, NVRAM_BACKUP_ALL, request, &status);
    gbinder_local_request_unref(request);

    g_debug("NVRAM HIDL reply=%s", reply ? "present" : "missing");
    if (status != 0 || reply == NULL) {
        if (reply != NULL)
            gbinder_remote_reply_unref(reply);
        return status < 0 ? status : -EIO;
    }

    gbinder_remote_reply_init_reader(reply, &reader);
    if (!gbinder_reader_read_int32(&reader, &hidl_status)) {
        g_debug("NVRAM HIDL missing HIDL status");
        gbinder_remote_reply_unref(reply);
        return -EPROTO;
    }

    g_debug("NVRAM HIDL hidl_status=%d", hidl_status);
    if (hidl_status != 0) {
        gbinder_remote_reply_unref(reply);
        return -EIO;
    }
    parsed = gbinder_reader_read_bool(&reader, &success);
    gbinder_remote_reply_unref(reply);

    if (!parsed) {
        g_debug("NVRAM HIDL missing boolean result");
        return -EPROTO;
    }

    g_debug("NVRAM HIDL result=%s", success ? "true" : "false");
    *ok = success;
    return 0;
}

int
nvram_restore_all_hidl(NvramHidlContext *h,
                       bool *ok)
{
    GBinderWriter writer;
    GBinderReader reader;
    gint32 hidl_status;
    GBinderLocalRequest *request;
    GBinderRemoteReply *reply;
    gboolean success = FALSE;
    gboolean parsed;
    int status = 0;

    if (ok == NULL)
        return -EINVAL;

    if (h == NULL || h->client == NULL)
        return -ENOTCONN;
    if (h->version < 11)
        return -EOPNOTSUPP;

    request = gbinder_client_new_request2(h->client, NVRAM_RESTORE_ALL);

    if (request == NULL)
        return -ENOTCONN;

    gbinder_local_request_init_writer(request, &writer);

    reply = gbinder_client_transact_sync_reply(h->client, NVRAM_RESTORE_ALL, request, &status);
    gbinder_local_request_unref(request);

    g_debug("NVRAM HIDL reply=%s", reply ? "present" : "missing");
    if (status != 0 || reply == NULL) {
        if (reply != NULL)
            gbinder_remote_reply_unref(reply);
        return status < 0 ? status : -EIO;
    }

    gbinder_remote_reply_init_reader(reply, &reader);
    if (!gbinder_reader_read_int32(&reader, &hidl_status)) {
        g_debug("NVRAM HIDL missing HIDL status");
        gbinder_remote_reply_unref(reply);
        return -EPROTO;
    }

    g_debug("NVRAM HIDL hidl_status=%d", hidl_status);
    if (hidl_status != 0) {
        gbinder_remote_reply_unref(reply);
        return -EIO;
    }
    parsed = gbinder_reader_read_bool(&reader, &success);
    gbinder_remote_reply_unref(reply);

    if (!parsed) {
        g_debug("NVRAM HIDL missing boolean result");
        return -EPROTO;
    }

    g_debug("NVRAM HIDL result=%s", success ? "true" : "false");
    *ok = success;
    return 0;
}

int
nvram_backup_to_bin_hidl(NvramHidlContext *h,
                         bool *ok)
{
    GBinderWriter writer;
    GBinderReader reader;
    gint32 hidl_status;
    GBinderLocalRequest *request;
    GBinderRemoteReply *reply;
    gboolean success = FALSE;
    gboolean parsed;
    int status = 0;

    if (ok == NULL)
        return -EINVAL;

    if (h == NULL || h->client == NULL)
        return -ENOTCONN;
    if (h->version < 11)
        return -EOPNOTSUPP;

    request = gbinder_client_new_request2(h->client, NVRAM_BACKUP_TO_BIN);

    if (request == NULL)
        return -ENOTCONN;

    gbinder_local_request_init_writer(request, &writer);

    reply = gbinder_client_transact_sync_reply(h->client, NVRAM_BACKUP_TO_BIN, request, &status);
    gbinder_local_request_unref(request);

    g_debug("NVRAM HIDL reply=%s", reply ? "present" : "missing");
    if (status != 0 || reply == NULL) {
        if (reply != NULL)
            gbinder_remote_reply_unref(reply);
        return status < 0 ? status : -EIO;
    }

    gbinder_remote_reply_init_reader(reply, &reader);
    if (!gbinder_reader_read_int32(&reader, &hidl_status)) {
        g_debug("NVRAM HIDL missing HIDL status");
        gbinder_remote_reply_unref(reply);
        return -EPROTO;
    }

    g_debug("NVRAM HIDL hidl_status=%d", hidl_status);
    if (hidl_status != 0) {
        gbinder_remote_reply_unref(reply);
        return -EIO;
    }
    parsed = gbinder_reader_read_bool(&reader, &success);
    gbinder_remote_reply_unref(reply);

    if (!parsed) {
        g_debug("NVRAM HIDL missing boolean result");
        return -EPROTO;
    }

    g_debug("NVRAM HIDL result=%s", success ? "true" : "false");
    *ok = success;
    return 0;
}

int
nvram_backup_to_bin_exx_hidl(NvramHidlContext *h,
                             const uint8_t *data,
                             size_t len,
                             bool *ok)
{
    GBinderWriter writer;
    GBinderReader reader;
    gint32 hidl_status;
    GBinderLocalRequest *request;
    GBinderRemoteReply *reply;
    gboolean success = FALSE;
    gboolean parsed;
    int status = 0;

    if (ok == NULL || (data == NULL && len != 0) || len > UINT_MAX)
        return -EINVAL;

    if (h == NULL || h->client == NULL)
        return -ENOTCONN;
    if (h->version < 11)
        return -EOPNOTSUPP;

    request = gbinder_client_new_request2(h->client, NVRAM_BACKUP_TO_BIN_EXX);

    if (request == NULL)
        return -ENOTCONN;

    gbinder_local_request_init_writer(request, &writer);
    gbinder_writer_append_hidl_vec(&writer, data, (guint)len, 1);

    reply = gbinder_client_transact_sync_reply(h->client, NVRAM_BACKUP_TO_BIN_EXX, request, &status);
    gbinder_local_request_unref(request);

    g_debug("NVRAM HIDL reply=%s", reply ? "present" : "missing");
    if (status != 0 || reply == NULL) {
        if (reply != NULL)
            gbinder_remote_reply_unref(reply);
        return status < 0 ? status : -EIO;
    }

    gbinder_remote_reply_init_reader(reply, &reader);
    if (!gbinder_reader_read_int32(&reader, &hidl_status)) {
        g_debug("NVRAM HIDL missing HIDL status");
        gbinder_remote_reply_unref(reply);
        return -EPROTO;
    }

    g_debug("NVRAM HIDL hidl_status=%d", hidl_status);
    if (hidl_status != 0) {
        gbinder_remote_reply_unref(reply);
        return -EIO;
    }
    parsed = gbinder_reader_read_bool(&reader, &success);
    gbinder_remote_reply_unref(reply);

    if (!parsed) {
        g_debug("NVRAM HIDL missing boolean result");
        return -EPROTO;
    }

    g_debug("NVRAM HIDL result=%s", success ? "true" : "false");
    *ok = success;
    return 0;
}

int
nvram_backup_to_bin_ex_hidl(NvramHidlContext *h,
                            uint32_t value,
                            bool *ok)
{
    GBinderWriter writer;
    GBinderReader reader;
    gint32 hidl_status;
    GBinderLocalRequest *request;
    GBinderRemoteReply *reply;
    gboolean success = FALSE;
    gboolean parsed;
    int status = 0;

    if (ok == NULL)
        return -EINVAL;

    if (h == NULL || h->client == NULL)
        return -ENOTCONN;
    if (h->version < 11)
        return -EOPNOTSUPP;

    request = gbinder_client_new_request2(h->client, NVRAM_BACKUP_TO_BIN_EX);

    if (request == NULL)
        return -ENOTCONN;

    gbinder_local_request_init_writer(request, &writer);
    gbinder_writer_append_int32(&writer, value);

    reply = gbinder_client_transact_sync_reply(h->client, NVRAM_BACKUP_TO_BIN_EX, request, &status);
    gbinder_local_request_unref(request);

    g_debug("NVRAM HIDL reply=%s", reply ? "present" : "missing");
    if (status != 0 || reply == NULL) {
        if (reply != NULL)
            gbinder_remote_reply_unref(reply);
        return status < 0 ? status : -EIO;
    }

    gbinder_remote_reply_init_reader(reply, &reader);
    if (!gbinder_reader_read_int32(&reader, &hidl_status)) {
        g_debug("NVRAM HIDL missing HIDL status");
        gbinder_remote_reply_unref(reply);
        return -EPROTO;
    }

    g_debug("NVRAM HIDL hidl_status=%d", hidl_status);
    if (hidl_status != 0) {
        gbinder_remote_reply_unref(reply);
        return -EIO;
    }
    parsed = gbinder_reader_read_bool(&reader, &success);
    gbinder_remote_reply_unref(reply);

    if (!parsed) {
        g_debug("NVRAM HIDL missing boolean result");
        return -EPROTO;
    }

    g_debug("NVRAM HIDL result=%s", success ? "true" : "false");
    *ok = success;
    return 0;
}
