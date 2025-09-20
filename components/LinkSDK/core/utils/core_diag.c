#include "core_diag.h"
#include <stdio.h>

static void _core_diag_default_callback(void *diag_handle, uint64_t timestamp, int32_t code, uint8_t *data, uint32_t data_len);

static void *g_diag_handle = NULL;
static core_diag_callback g_diag_cb = _core_diag_default_callback;

static void _core_diag_default_callback(void *diag_handle, uint64_t timestamp, int32_t code, uint8_t *data, uint32_t data_len)
{
    // 打印诊断信息
//    printf("Timestamp: %llu\n", timestamp);
//    printf("Code: %ld\n", code);
//    printf("Data Length: %lu\n", data_len);
//    printf("%s line %d : Timestamp = %llu, Code = %ld, Data Length = %lu\n", __FILE_NAME__, __LINE__, timestamp, code, data_len);

    // 打印数据内容
    if (data != NULL && data_len > 0) {
//        printf("%s line %d : Data: ", __FILE_NAME__, __LINE__);
        for (uint32_t i = 0; i < data_len; i++) {
            printf("%02x ", data[i]);
        }
        printf("\n");
    }
}

void core_diag_set_cb(void *diag_handle, core_diag_callback cb)
{
    if (cb == NULL) {
        g_diag_cb = _core_diag_default_callback;
        g_diag_handle = NULL;
    }else{
        g_diag_handle = diag_handle;
        g_diag_cb = cb;
    }
}

void core_diag(bo_sysdep_portfile_t *sysdep, int32_t code, uint8_t *data, uint32_t data_len)
{
    g_diag_cb(g_diag_handle, core_log_get_timestamp(sysdep), code, data, data_len);
}
