#ifndef _CORE_GLOBAL_H_
#define _CORE_GLOBAL_H_

#if defined(__cplusplus)
extern "C" {
#endif

#include "core_stdinc.h"
#include "aiot_state_api.h"
#include "aiot_sysdep_api.h"

#define CORE_GLOBAL_MODULE_NAME "global"

int32_t core_global_init(bo_sysdep_portfile_t *sysdep);

/**
 * @brief 生成下一个 alink_id，并将其返回
 * @param sysdep
 * @param alink_id
 * @return
 */
uint64_t core_global_alink_id_next(bo_sysdep_portfile_t *sysdep, uint64_t *alink_id);

int32_t core_global_set_mqtt_backup_ip(bo_sysdep_portfile_t *sysdep, char ip[16]);
int32_t core_global_get_mqtt_backup_ip(bo_sysdep_portfile_t *sysdep, char ip[16]);
int32_t core_global_deinit(bo_sysdep_portfile_t *sysdep);

#if defined(__cplusplus)
}
#endif

#endif

