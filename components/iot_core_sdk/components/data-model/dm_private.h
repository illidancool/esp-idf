/**
 * @file dm_private.h
 * @brief 数据模型模块内部头文件
 * @date 2020-01-20
 *
 * @copyright Copyright (C) 2023-2030
 *
 */

#ifndef __DM_PRIVATE_H__
#define __DM_PRIVATE_H__

#if defined(__cplusplus)
extern "C" {
#endif

#include "core_stdinc.h"
#include "core_string.h"
#include "core_log.h"
#include "core_diag.h"
#include "core_global.h"
#include "core_mqtt.h"

#include "aiot_sysdep_api.h"
#include "aiot_state_api.h"
#include "aiot_mqtt_api.h"
#include "bo_dm_api.h"

/* 模块内部名 */
#define DATA_MODEL_MODULE_NAME          "dm"

/* ALINK请求的JSON格式 */
#define ALINK_REQUEST_FMT               "{\"id\":\"%s\",\"version\":\"1.0\",\"params\":%s,\"sys\":{\"ack\":%s}}"
/* ALINK应答的JSON格式 */
#define ALINK_RESPONSE_FMT              "{\"id\":\"%s\",\"code\":%s,\"data\":%s}"   // 应答的 JSON 格式字符串模板
#define ALINK_JSON_KEY_ID               "id"
#define ALINK_JSON_KEY_CODE             "code"
#define ALINK_JSON_KEY_PARAMS           "params"
#define ALINK_JSON_KEY_DATA             "data"
#define ALINK_JSON_KEY_MESSAGE          "message"

/*
 * @remark REPORT和REQUEST的关系，REPLY和RESPONSE的关系
 * REPORT表示模组上报 上行消息和ALINK中的REQUEST作用相同
 * REPLY表示模组响应 上行消息和ALINK中的RESPONSE作用相同
 * */

/* BLINK主动上报的JSON格式 */
#define BLINK_REPORT_FMT    "{\"msgId\":\"%s\",\"time\":%s,\"data\":%s,\"sys\":{\"ack\":%s}}"   // 主动上报的JSON 格式字符串模板
/* BLINK响应上报的JSON格式 */
#define BLINK_REPLY_FMT     "{\"msgId\":\"%s\",\"time\":\"%s\",\"code\":%s,\"data\":%s}" //响应上报的JSON格式字符串模板

///* BLINK事件上报的JSON格式  */
//#define BLINK_REPORT_EVENT_FMT     "{\"msgId\":\"%s\",\"time\":%s,\"type\":\"%s\",\"data\":%s,\"sys\":{\"ack\":%s}}"   //事件上报的JSON格式字符串模板
/* BLINK属性设置响应上报的JSON格式 */
#define BLINK_REPLY_PROPERTY_FMT     "{\"msgId\":\"%s\",\"time\":\"%s\",\"code\":%s}" //属性设置的响应 上行消息的
// JSON格式字符串模板，未来可以用做其他的响应消息的格式  "data":{"code":"st_pmp_srv","params":{"pmp_st":1}}
/* BLINK服务调用响应上报的JSON格式 */
#define BLINK_REPLY_SERVICE_FMT           "{\"msgId\":\"%s\",\"time\":%s,\"code\":%s}"
//#define BLINK_REPLY_SERVICE_FMT              "{\"msgId\":\"%s\",\"time\":\"%s\",\"code\":%s\",\"data\":%s}"
//服务调用的响应 上行消息的JSON格式字符串模板

#define BLINK_JSON_MSG_ID               "msgId"
#define BLINK_JSON_TIME             "time"
#define BLINK_JSON_SYS            "sys"
#define BLINK_JSON_SYS_ACK            "ack"
#define BLINK_JSON_CODE          "code"
#define BLINK_JSON_DATA             "data"
//#define BLINK_JSON_SYS             "sys"
//#define BLINK_JSON_ACK             "ack"
//#define BLINK_JSON_MESSAGE             "message"

#define BLINK_JSON_NULL               "{}"

/* 诊断消息类型 */
#define DM_DIAG_MSG_TYPE_REPORT            (0x00) // 诊断消息类型为上报 上行消息（原来的REQ）
#define DM_DIAG_MSG_TYPE_REPLY            (0x01) // 诊断消息类型为响应 下行消息（原来的RSP）

#define DM_FREE(ptr)                    do {if (ptr) {dm_handle->sysdep->core_sysdep_free(ptr); ptr = NULL;}} while (0)

/* data-model模块的上下文结构体定义 */
typedef struct {
    bo_sysdep_portfile_t *sysdep;// 系统依赖接口指针
    void *mqtt_handle; // mqtt句柄
    bo_dm_recv_handler_t recv_handler;// 数据模型接收处理函数
    void *userdata; // 用户数据指针
    uint8_t post_reply; // 是否需要回复标志
} dm_handle_t;

/* data-model内部发送函数原型定义 */
typedef int32_t (*dm_msg_send_func_t)(dm_handle_t *handle, const char *topic, const bo_dm_msg_t *msg,uint64_t *msgid);

/* 包含上行topic和对应处理函数的结构体定义 */
typedef struct {
    char *topic;
    dm_msg_send_func_t func;
} dm_send_topic_map_t;

/* 包含下行topic和对应处理函数的结构体定义 */
typedef struct {
    char *topic;
    aiot_mqtt_recv_handler_t func;
} dm_recv_topic_map_t;

#if defined(__cplusplus)
}
#endif

#endif /* #ifndef __DM_PRIVATE_H__ */

