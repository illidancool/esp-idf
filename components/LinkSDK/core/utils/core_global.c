#include "core_global.h"

typedef struct {
    void *mutex;            // 指向互斥锁的指针，用于线程同步
    uint8_t is_inited;      // 标志变量，指示是否已初始化（1 表示已初始化，0 表示未初始化）
    uint32_t used_count;    // 使用计数器，记录使用次数
    uint64_t alink_id;       // 存储当前的 alink ID
    char mqtt_backup_ip[16];// 存储 MQTT 备份 IP 地址，长度为 16 字节
} g_core_global_t;

g_core_global_t g_core_global = {NULL, 0, 0, 0, {0}};

int32_t core_global_init(bo_sysdep_portfile_t *sysdep)
{
    if (g_core_global.is_inited == 1) {
        g_core_global.used_count++;
        return STATE_SUCCESS;
    }
    g_core_global.is_inited = 1;


    g_core_global.mutex = sysdep->core_sysdep_mutex_init();
    g_core_global.used_count++;

    return STATE_SUCCESS;
}

uint64_t core_global_alink_id_next(bo_sysdep_portfile_t *sysdep, uint64_t *alink_id)
{
    uint64_t id = 0;
    sysdep->core_sysdep_mutex_lock(g_core_global.mutex);
    g_core_global.alink_id++;
//    if (g_core_global.alink_id < 0) {
//        g_core_global.alink_id = 0;
//    }
    id = g_core_global.alink_id;
    sysdep->core_sysdep_mutex_unlock(g_core_global.mutex);

    *alink_id = id;
    return STATE_SUCCESS;
}

int32_t core_global_set_mqtt_backup_ip(bo_sysdep_portfile_t *sysdep, char ip[16])
{
    uint8_t buffer_size = 16;
    sysdep->core_sysdep_mutex_lock(g_core_global.mutex);
    memset(g_core_global.mqtt_backup_ip, 0, buffer_size);
    if(strlen(ip) > buffer_size) {
        return STATE_USER_INPUT_OUT_RANGE;
    }
    memcpy(g_core_global.mqtt_backup_ip, ip, strlen(ip));
    sysdep->core_sysdep_mutex_unlock(g_core_global.mutex);

    return STATE_SUCCESS;
}

int32_t core_global_get_mqtt_backup_ip(bo_sysdep_portfile_t *sysdep, char ip[16])
{
    sysdep->core_sysdep_mutex_lock(g_core_global.mutex);
    memcpy(ip, g_core_global.mqtt_backup_ip, strlen(g_core_global.mqtt_backup_ip));
    sysdep->core_sysdep_mutex_unlock(g_core_global.mutex);

    return STATE_SUCCESS;
}

int32_t core_global_deinit(bo_sysdep_portfile_t *sysdep)
{
    if (g_core_global.used_count > 0) {
        g_core_global.used_count--;
    }

    if (g_core_global.used_count != 0) {
        return STATE_SUCCESS;
    }
    sysdep->core_sysdep_mutex_deinit(&g_core_global.mutex);

    g_core_global.mutex = NULL;
    g_core_global.is_inited = 0;
    g_core_global.used_count = 0;

    return STATE_SUCCESS;
}

