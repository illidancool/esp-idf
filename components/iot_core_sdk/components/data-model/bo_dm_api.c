/**
 * @file bo_dm_api.c
 * @brief 数据模型模块接口实现文件, 包含了支持物模型数据格式通信的所有接口实现
 * @date 2025-01-16
 *
 * @copyright Copyright (C) 2023-2030
 *
 */
#include <stdio.h>
#include <inttypes.h>
#include <esp_random.h>
#include "dm_private.h"

#include "cJSON.h"    //#j
#include "core_sdk.h" //#j
#include "protocol.h" //#j
#include "utils.h"    //#j

/* --- 1 以下为函数声明 --- */
/* --- 1.1.1 以下为 业务消息 发送函数声明  --- */
static int32_t
_dm_send_property_report(dm_handle_t *handle, const char *topic, const bo_dm_msg_t *msg, uint64_t *msgid);

static int32_t
_dm_send_property_set_reply(dm_handle_t *handle, const char *topic, const bo_dm_msg_t *msg, uint64_t *msgid);

static int32_t _dm_send_event_report(dm_handle_t *handle, const char *topic, const bo_dm_msg_t *msg, uint64_t *msgid);

static int32_t
_dm_send_async_service_invoke_reply(dm_handle_t *handle, const char *topic, const bo_dm_msg_t *msg, uint64_t *msgid);

static int32_t _dm_send_ota_inform(dm_handle_t *handle, const char *topic, const bo_dm_msg_t *msg, uint64_t *msgid);
/* --- 1.1.1 以上为 业务消息 发送函数声明  --- */
/* --- 1.2.1 以下为 业务消息 接收函数声明 --- */
static void _dm_recv_property_report_reply_handler(void *handle, const bo_mqtt_recv_t *msg, void *userdata);

static void _dm_recv_property_set_handler(void *handle, const bo_mqtt_recv_t *msg, void *userdata);

static void _dm_recv_event_report_reply_handler(void *handle, const bo_mqtt_recv_t *msg, void *userdata);

static void _dm_recv_async_service_invoke_handler(void *handle, const bo_mqtt_recv_t *msg, void *userdata);

static void _dm_recv_ota_upgrade_handler(void *handle, const bo_mqtt_recv_t *msg, void *userdata);
/* --- 1.2.1 以上为 业务消息 接收函数声明 --- */

/* --- 1 以上为函数声明 --- */


// 定义发送主题映射数组，用于将 业务消息 类型与对应的 MQTT 主题和发送函数关联起来
static const dm_send_topic_map_t g_dm_send_topic_mapping[BO_DMMSG_MAX] = {
        {"/%s/%s/user/thing/property/report", // 属性上报：主动上报：设备mcu上报给模组，模组向云端上报属性值
                _dm_send_property_report},
        {"/%s/%s/user/thing/property/set_reply", // 响应数据 设备在设置属性之后，默认不对属性设置做出响应，除非云端在消息中显示指定ack为1
                _dm_send_property_set_reply},
        {"/%s/%s/user/thing/event/report", // 设备主动向云端上报设备事件
                _dm_send_event_report},
        {"/%s/%s/user/thing/service/invoke_reply", // 设置执行动作完成后向云端响应结果信息
                _dm_send_async_service_invoke_reply},
        {"/%s/%s/user/ota/inform", // 设备上报固件升级信息
                _dm_send_ota_inform},
};

// 定义接收主题映射数组，用于将 MQTT 主题与 业务消息 对应的回调函数关联
static const dm_recv_topic_map_t g_dm_recv_topic_mapping[] = {
        {
                "/+/+/user/thing/property/report_reply", // 云端对设备上报的属性值进行回复
                _dm_recv_property_report_reply_handler,
        },
        {
                "/+/+/user/thing/property/set",
                _dm_recv_property_set_handler,
        },
        {
                "/+/+/user/thing/event/report_reply",
                _dm_recv_event_report_reply_handler,
        },
        {
                "/+/+/user/thing/service/invoke",
                _dm_recv_async_service_invoke_handler,
        },
        {
                "/+/+/user/ota/upgrade",
                _dm_recv_ota_upgrade_handler,
        },
};

/*作用是将诊断数据附加到诊断系统中。它会根据消息类型和消息标识符生成诊断数据，并调用
 * core_diag 函数将这些数据记录到系统中。 */
//static void _append_diag_data(dm_handle_t *dm_handle, uint8_t msg_type, int32_t msg_id) {
//    /* append diagnose data */
//    uint8_t diag_data[] = {0x00, 0x30, 0x01, 0x00, 0x00, 0x31,
//                           0x04, 0x00, 0x00, 0x00, 0x00};
//    diag_data[3] = msg_type;
//    diag_data[7] = (msg_id >> 24) & 0xFF;
//    diag_data[8] = (msg_id >> 16) & 0xFF;
//    diag_data[9] = (msg_id >> 8) & 0xFF;
//    diag_data[10] = msg_id & 0xFF;
//    core_diag(dm_handle->sysdep, STATE_DM_BASE, diag_data, sizeof(diag_data));
//}

static void _append_diag_data(dm_handle_t *dm_handle, uint8_t msg_type, uint64_t msg_id) {
    /* append diagnose data */
    uint8_t diag_data[] = {0x00, 0x30, 0x01, 0x00, 0x00, 0x31,
                           0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    diag_data[3] = msg_type;
    diag_data[7] = (msg_id >> 56) & 0xFF;
    diag_data[8] = (msg_id >> 48) & 0xFF;
    diag_data[9] = (msg_id >> 40) & 0xFF;
    diag_data[10] = (msg_id >> 32) & 0xFF;
    diag_data[11] = (msg_id >> 24) & 0xFF;
    diag_data[12] = (msg_id >> 16) & 0xFF;
    diag_data[13] = (msg_id >> 8) & 0xFF;
    diag_data[14] = msg_id & 0xFF;
    core_diag(dm_handle->sysdep, STATE_DM_BASE, diag_data, sizeof(diag_data));
}

/*
 * _dm_setup_topic_mapping(...)函数的作用是将WIFI模组的接收主题（接收主题指的就是订阅主题）和对应的回调函数映射到MQTT
 * 实例中。 它遍历 g_dm_recv_topic_mapping 数组中的每个主题，并将其添加到MQTT
 * 实例的主题映射中。 接收主题指的就是订阅主题。在
 * MQTT协议中，客户端通过订阅主题来接收相应主题的消息。
 * */
static int32_t _dm_setup_topic_mapping(void *mqtt_handle, void *dm_handle) {
    //#j
    uint32_t i = 0;
    int32_t res = STATE_SUCCESS;

    for (i = 0; i < sizeof(g_dm_recv_topic_mapping) / sizeof(dm_recv_topic_map_t);
         i++) {
        bo_mqtt_topic_map_t topic_mapping;
        topic_mapping.topic = g_dm_recv_topic_mapping[i].topic;
        topic_mapping.handler = g_dm_recv_topic_mapping[i].func;
        topic_mapping.userdata = dm_handle;

        // 设置主题映射
        res = bo_mqtt_setopt(mqtt_handle, AIOT_MQTTOPT_APPEND_TOPIC_MAP, &topic_mapping);
        if (res < 0) {
            break;
        }
    }
    return res;
}

/**
 * @brief 根据消息类型和设备信息，生成用于发送的 MQTT 主题字符串
 * @param[in] dm_handle 数据模型句柄
 * @param[in] msg 消息结构体，包含消息类型和设备信息
 * @param[out] topic 生成的 MQTT 主题字符串指针的指针（char * 表示一个指向字符的指针。char ** 表示一个指向字符指针的指针）
 * @return int32_t  返回执行结果
 */
static int32_t _dm_prepare_send_topic(dm_handle_t *dm_handle, const bo_dm_msg_t *msg, char **topic) {
    char *src[4];
    uint8_t src_count = 0;
    char *pk = NULL;
    char *dn = NULL;

    if (NULL == msg->product_key && NULL == core_mqtt_get_product_key(dm_handle->mqtt_handle)) {
        return STATE_USER_INPUT_MISSING_PRODUCT_KEY;
    }
    if (NULL == msg->device_name && NULL == core_mqtt_get_device_name(dm_handle->mqtt_handle)) {
        return STATE_USER_INPUT_MISSING_DEVICE_NAME;
    }

    pk = (msg->product_key != NULL) ? msg->product_key : core_mqtt_get_product_key(dm_handle->mqtt_handle);
    dn = (msg->device_name != NULL) ? msg->device_name : core_mqtt_get_device_name(dm_handle->mqtt_handle);

    switch (msg->type) {
        case BO_DMMSG_PROPERTY_REPORT: {
            src[0] = pk;
            src[1] = dn;
            src_count = 2;
        }
            break;
        case BO_DMMSG_PROPERTY_SET_REPLY: {
            src[0] = pk;
            src[1] = dn;
            src_count = 2;
        }
            break;
        case BO_DMMSG_EVENT_REPORT: {
            src[0] = pk;
            src[1] = dn;
            src_count = 2;
        }
            break;
//            当前规则，无需event_id作为topic的一部分
//        {
//            if (msg->data.event_report.event_id == NULL) {
//                return STATE_DM_EVENT_ID_IS_NULL;
//            }
//            src[0] = pk;
//            src[1] = dn;
//            src[2] = msg->data.event_report.event_id;
//            src_count = 3;
//        }
//            break;
        case BO_DMMSG_ASYNC_SERVICE_INVOKE_REPLY: {
            src[0] = pk;
            src[1] = dn;
            src_count = 2;
        }
            break;
//  当前规则，无需service_id作为topic的一部分
            //        {
//            if (msg->data.async_service_invoke_reply.service_id == NULL) {
//                return STATE_DM_SERVICE_ID_IS_NULL;
//            }
//            src[0] = pk;
//            src[1] = dn;
//            src[2] = msg->data.async_service_invoke_reply.service_id;
//            src_count = 3;
//        }
//            break;
        case BO_DMMSG_OTA_INFORM: {
            src[0] = pk;
            src[1] = dn;
            src_count = 2;
        }
            break;

        default:
            return STATE_USER_INPUT_OUT_RANGE;
    }

    return core_sprintf(dm_handle->sysdep, topic,
                        g_dm_send_topic_mapping[msg->type].topic, src, src_count,
                        DATA_MODEL_MODULE_NAME);
}

/* --- 2 以下为 基础函数  --- */
void generate_uuid(char *uuid) {
    uint8_t random_bytes[16];
    esp_fill_random(random_bytes, sizeof(random_bytes));

    snprintf(uuid, 37, "%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x",
             random_bytes[0], random_bytes[1], random_bytes[2], random_bytes[3],
             random_bytes[4], random_bytes[5],
             random_bytes[6], random_bytes[7],
             random_bytes[8], random_bytes[9],
             random_bytes[10], random_bytes[11], random_bytes[12], random_bytes[13], random_bytes[14],
             random_bytes[15]);
}

//static int32_t _dm_send_blink_report(dm_handle_t *handle, const char *topic, char *data) {
//    char *payload = NULL;
//    uint64_t msgid = 0;
//    uint64_t time = 0;
//    char msgid_string[21] = {0};
//    char time_string[21] = {0};
//    char *src[4] = {NULL};
//    int32_t res = false;
////    uint8_t ret;
//
//    msgid_dpid_map_t msgid_dpid_mapping = {0};
//    const dp_mapping_t *dp_mapping = NULL;
//
//    if (NULL == data) {
//        return STATE_DM_MSG_PARAMS_IS_NULL;
//    }
//
//
////    time = get_millisecond_timestamp();
////    core_global_alink_id_next(handle->sysdep, &msgid); // 生成自增消息ID
////    printf("%s line %d : msgid = %llu  \n", __FILE_NAME__, __LINE__, msgid); //#j调试代码
////    msgid = msgid + time; // 生成上报云端的消息ID：确保消息唯一
////    printf("%s line %d : msgid+time = %llu  \n", __FILE_NAME__, __LINE__, msgid); //#j调试代码
//
//    msgid = gen_unique_msgid(handle->sysdep); // 生成唯一消息ID
//    core_uint642str(msgid, msgid_string, NULL); // 将消息 ID 转换为字符串格式
//    core_uint642str(time, time_string, NULL); // 将时间戳转换为字符串格式
//
//    printf("%s line %d : msgid = %llu, Current time = %llu, data = %s \n", __FILE_NAME__, __LINE__, msgid, time,
//           data); //#j调试代码
//
//    _append_diag_data(handle, DM_DIAG_MSG_TYPE_REPORT, msgid);
//    printf("%s line %d :  _append_diag_data finish !!!  \n", __FILE_NAME__, __LINE__); //#j调试代码
//
//    /*消息ID与DPID映射关系赋值*/
//    cJSON *json = cJSON_Parse(data);
//    if (json == NULL) {
//        printf("%s line %d : JSON parsing failed !!! \n", __FILE_NAME__, __LINE__); //错误日志：提示
//        return -1; // 解析失败，返回
//    }
//
////    printf("%s line %d : dp name=%s\n", __FILE_NAME__, __LINE__, json->child->string); //#j调试代码
//    dp_mapping = get_dp_mapping_by_key(json->child->string); //根据键名获取dpid
//
//    if (dp_mapping == NULL) {
//        printf("%s line %d : get_dp_mapping_by_key failed!!!  \n", __FILE_NAME__, __LINE__); //错误日志：提示
//        return res;
//    }
//
//    msgid_dpid_mapping.msg_id = msgid;  //msgid写入消息ID、DPID与响应映射记录循环队列
//    msgid_dpid_mapping.dp_id = dp_mapping->dpid;  //dpid写入消息ID、DPID与响应映射记录循环队列
//    msgid_dpid_mapping.ack = handle->post_reply;  //ack写入消息ID、DPID与响应映射记录循环队列
//    msgid_dpid_mapping.data = data;   //data写入消息ID、DPID与响应映射记录循环队列
//    msgid_dpid_mapping.data_len = strlen(data);   //data_len写入消息ID、DPID与响应映射记录循环队列
//
//    printf("%s line %d :  data = %s  \n", __FILE_NAME__, __LINE__, data); //#j调试代码
//
//    //****   将数据保存到队列中（循环队列方案）*****
//    res = add_circular_queue(&g_md_cq, &msgid_dpid_mapping);
////    monitor_circular_queue(&g_md_cq); //#j调试代码：打印添加队列的内容
//
//    if (res == false) {
//        printf("%s line %d : 添加记录到循环队列 失败！！！  \n", __FILE_NAME__, __LINE__); //错误日志：提示
////        printf("%s line %d :  add_circular_queue failed !!!  \n", __FILE_NAME__, __LINE__); //错误日志：提示
//    }
//
//    src[0] = msgid_string;
//    src[1] = time_string;
//    src[2] = data;
//    src[3] = (0 == handle->post_reply) ? "0" : "1";
//// "{\"msgId\":\"%s\",\"time\":\"%s\",\"data\":%s,\"sys\":{\"ack\":%s}}"
////    "{\"msgId\":\"%s\",\"time\":%s,\"type\":\"%s\",\"data\":%s,\"sys\":{\"ack\":%s}}"
////{"set_tmp":{"value":45,"time":1737473159690}}
//    res = core_sprintf(handle->sysdep, &payload, BLINK_REPORT_FMT, src,
//                       sizeof(src) / sizeof(char *), DATA_MODEL_MODULE_NAME);
//    if (res < 0) {
//        return res;
//    }
//
//    res = aiot_mqtt_pub(handle->mqtt_handle, (char *) topic, (uint8_t *) payload,
//                        strlen(payload), 0);
//    handle->sysdep->core_sysdep_free(payload);
//
////    if (STATE_SUCCESS == res) {
////        return msgid;
////    }
//    cJSON_Delete(json); // 释放 cJSON 对象
//    return res;
//}
/* --- 2.1 以下为 业务消息 基础函数  --- */
/**
 * @brief 发送主动消息：业务消息
 * @details 发送属性上报或事件上报 主动json数据到云端，是由设备mcu首先发送给模组，再由模组开始的通信过程
 * @param[in] handle 数据模型句柄
 * @param[in] topic MQTT 主题字符串
 * @param[in] data 上报的消息数据，JSON 格式
 * @return int32_t 返回执行结果，>=0 表示成功，<0 表示失败
 */
static int32_t _dm_send_blink_report(dm_handle_t *handle, const char *topic, char *data, uint64_t *msgid) {
    uint64_t local_msgid = 0;
    uint64_t *p_msgid = NULL;
    uint64_t time = 0;
    char msgid_string[21] = {0};
    char time_string[21] = {0};
    char *payload = NULL;
    char *src[4] = {NULL};
    int32_t res = STATE_SUCCESS;

    if (NULL == data) {
        return STATE_DM_MSG_PARAMS_IS_NULL;
    }

    // 如果外部未传入 msgid，则在函数内部生成
//    if (msgid == NULL) {
//        uint64_t temp_msgid = gen_unique_msgid(handle->sysdep); // 生成唯一消息ID
//        msgid = &temp_msgid; // 将生成的消息ID赋值给msgid
//    }
    // 如果外部未传入 msgid，则在函数内部生成，用于本次发送
    if (msgid == NULL) {
        local_msgid = gen_unique_msgid(handle->sysdep);
        p_msgid = &local_msgid;
    } else {
        p_msgid = msgid;
    }


    time = get_millisecond_timestamp();
    core_uint642str(*p_msgid, msgid_string, NULL);
    core_uint642str(time, time_string, NULL);

//    printf("%s line %d : msgid = %llu, Current time = %llu, data = %s \n", __FILE_NAME__, __LINE__, *msgid, time, data);  //#j调试代码

    _append_diag_data(handle, DM_DIAG_MSG_TYPE_REPORT, *p_msgid); //函数的作用是将诊断数据附加到诊断系统中。它根据消息类型 (msg_type) 和消息标识符 (msg_id) 生成诊断数据，并调用 core_diag 函数将这些数据记录到系统中。

    src[0] = msgid_string;
    src[1] = time_string;
    src[2] = data;
    src[3] = (0 == handle->post_reply) ? "0" : "1"; // 0表示不需要云端回复，1表示需要云端回复

    res = core_sprintf(handle->sysdep, &payload, BLINK_REPORT_FMT, src, sizeof(src) / sizeof(char *),
                       DATA_MODEL_MODULE_NAME);
    if (res < 0) {
        return res;
    }

    res = aiot_mqtt_pub(handle->mqtt_handle, (char *) topic, (uint8_t *) payload, strlen(payload), 0);
    handle->sysdep->core_sysdep_free(payload);

    return res;
}

/**
 * @brief 发送响应消息：业务消息
 * @details 发送属性设置或服务调用响应json数据到云端
 * @param[in] handle 数据模型句柄
 * @param[in] topic MQTT 主题字符串
 * @param[in] msg_id 消息 ID
 * @param[in] code 回复状态码
 * @param[in] data 回复数据，JSON 格式
 * @return int32_t 返回执行结果，>=0 表示成功，<0 表示失败
 */
static int32_t
_dm_send_blink_reply(dm_handle_t *handle, const char *topic, uint64_t msg_id, uint32_t code, char *data) {
    char *payload = NULL;
    uint64_t time = 0;
    char msgid_string[21] = {0};
    char time_string[21] = {0};
//    char code_string[2] = {0};
    char code_string[11] = {0};
    char *src[4] = {NULL};
    int32_t res = STATE_SUCCESS;

//    if (NULL == data) {
//        return STATE_DM_MSG_DATA_IS_NULL;
//    }

    time = get_millisecond_timestamp();
    core_uint642str(msg_id, msgid_string, NULL);
    core_uint642str(time, time_string, NULL);
    core_uint2str(code, code_string, NULL);

    src[0] = msgid_string;
    src[1] = time_string;
    src[2] = code_string;;
    src[3] = data;

    printf("%s line %d : code_string = %s  \n", __FILE_NAME__, __LINE__, code_string); //#j调试代码

    res = core_sprintf(handle->sysdep, &payload, BLINK_REPLY_FMT, src,
                       sizeof(src) / sizeof(char *), DATA_MODEL_MODULE_NAME);
//    res = core_sprintf(handle->sysdep, &payload, BLINK_REPLY_PROPERTY_FMT, src,
//                       sizeof(src) / sizeof(char *), DATA_MODEL_MODULE_NAME);
    if (res < 0) {
        return res;
    }

    res = aiot_mqtt_pub(handle->mqtt_handle, (char *) topic, (uint8_t *) payload,
                        strlen(payload), 0);
    handle->sysdep->core_sysdep_free(payload);

    return res;
}

//（弃用）使用_dm_send_blink_reply通用函数代替此函实现
#if HISTORY_CODE_ENABLE
static int32_t _dm_send_blink_reply_service(dm_handle_t *handle, const char *topic, uint64_t msg_id, uint32_t code,
                                            char *data) {
    char *payload = NULL;
    uint64_t time = 0;
    char id_string[21] = {0};
    char time_string[21] = {0};
    char code_string[11] = {0};
    char *src[3] = {NULL};
    int32_t res = STATE_SUCCESS;
    time = get_millisecond_timestamp();

    core_uint642str(msg_id, id_string, NULL);
    core_uint642str(time, time_string, NULL);
    core_uint2str(code, code_string, NULL);

    src[0] = id_string;
    src[1] = time_string;
    src[2] = code_string;
//    src[3] = data;
//    src[3] =   "{\"code\":\"st_pmp_srv\",\"params\":{\"pmp_st\":1}}";
//    printf("Data: %s\n", data);//#j调试代码
    // 打印 src[3] 的内容
//    printf("src[3]: %s\n", src[3]);
// 使用 core_sprintf 函数格式化字符串并生成 MQTT 消息的有效负载
    res = core_sprintf(handle->sysdep, &payload, BLINK_REPLY_SERVICE_FMT, src,
                       sizeof(src) / sizeof(char *), DATA_MODEL_MODULE_NAME);
    if (res < 0) {
        return res;
    }
    printf("%s line %d :  payload = %s  \n", __FILE_NAME__, __LINE__, data); //#j调试代码

    // 发布 MQTT 消息到指定主题
    res = aiot_mqtt_pub(handle->mqtt_handle, (char *) topic, (uint8_t *) payload,
                        strlen(payload), 0);
    handle->sysdep->core_sysdep_free(payload);

    return res;
}
#endif
/* --- 2.1 以上为 业务消息 基础函数  --- */
/* --- 2 以上为 基础函数  --- */

/* --- 3 以下为 发送函数  --- */
/*
 * _dm_send_property_post(...)函数的作用是向云端上报属性值。
 */
/* --- 3.1 以下为 业务消息 发送函数  --- */
/**
 * @brief 发送属性上报消息
 * @param[in] handle 数据模型句柄
 * @param[in] topic MQTT 主题字符串
 * @param[in] msg 消息结构体，包含消息类型和设备信息
 * @return int32_t 返回执行结果，>=0 表示成功，<0 表示失败
 */
static int32_t
_dm_send_property_report(dm_handle_t *handle, const char *topic, const bo_dm_msg_t *msg, uint64_t *msgid) {
    return _dm_send_blink_report(handle, topic, msg->data.property_report.data, msgid);
}

/**
 * @brief 发送属性设置回复消息
 * @param[in] handle 数据模型句柄
 * @param[in] topic MQTT 主题字符串
 * @param[in] msg 消息结构体，包含消息类型和设备信息
 * @return int32_t 返回执行结果，>=0 表示成功，<0 表示失败
 */
static int32_t
_dm_send_property_set_reply(dm_handle_t *handle, const char *topic, const bo_dm_msg_t *msg, uint64_t *msgid) {
//    printf("jy aiot_dm_api.c line 326 : _dm_send_property_set_reply\n"); //#j调试代码
    return _dm_send_blink_reply(handle, topic, msg->data.property_set_reply.msg_id, msg->data.property_set_reply.code,
                                msg->data.property_set_reply.data);
}

/**
 * @brief 发送事件上报消息
 * @param[in] handle 数据模型句柄
 * @param[in] topic MQTT 主题字符串
 * @param[in] msg 消息结构体，包含消息类型和设备信息
 * @return int32_t 返回执行结果，>=0 表示成功，<0 表示失败
 */
static int32_t _dm_send_event_report(dm_handle_t *handle, const char *topic, const bo_dm_msg_t *msg, uint64_t *msgid) {
    return _dm_send_blink_report(handle, topic, msg->data.event_report.data, msgid);
}

/**
 * @brief 发送异步服务调用回复消息
 * @param[in] handle 数据模型句柄
 * @param[in] topic MQTT 主题字符串
 * @param[in] msg 消息结构体，包含消息类型和设备信息
 * @return int32_t 返回执行结果，>=0 表示成功，<0 表示失败
 */
static int32_t
_dm_send_async_service_invoke_reply(dm_handle_t *handle, const char *topic, const bo_dm_msg_t *msg, uint64_t *msgid) {
    return _dm_send_blink_reply(handle, topic, msg->data.async_service_invoke_reply.msg_id, msg->data
            .async_service_invoke_reply.code, msg->data.async_service_invoke_reply.data);
}

/**
 * @brief 发送 OTA 升级通知消息
 * @param[in] handle 数据模型句柄
 * @param[in] topic MQTT 主题字符串
 * @param[in] msg 消息结构体，包含消息类型和设备信息
 * @return int32_t 返回执行结果，>=0 表示成功，<0 表示失败
 */
static int32_t _dm_send_ota_inform(dm_handle_t *handle, const char *topic, const bo_dm_msg_t *msg, uint64_t *msgid) {
    printf("Parameters - handle: %p, topic: %s, msg: %p\n", handle, topic, msg);//#j调试代码
    return 0;
}
/* --- 3.1 以上为 业务消息 发送函数  --- */
/* --- 3 以上为 发送函数  --- */

/* --- 4 以下为 接收函数  --- */
static int32_t
_dm_get_topic_level(bo_sysdep_portfile_t *sysdep, char *topic, uint32_t topic_len, uint8_t level, char **level_name) {
    uint32_t i = 0;
    uint16_t level_curr = 0;
    char *p_open = NULL;
    char *p_close = NULL;
    char *p_name = NULL;
    uint16_t name_len = 0;

    for (i = 0; i < (topic_len - 1); i++) {
        if (topic[i] == '/') {
            level_curr++;
            if (level_curr == level && p_open == NULL) {
                p_open = topic + i + 1;
            }

            if (level_curr == (level + 1) && p_close == NULL) {
                p_close = topic + i;
            }
        }
    }

    if (p_open == NULL) {
        return STATE_DM_INTERNAL_TOPIC_ERROR;
    }
    if (p_close == NULL) {
        p_close = topic + topic_len;
    }

    name_len = p_close - p_open;
    p_name = sysdep->core_sysdep_malloc(name_len + 1, DATA_MODEL_MODULE_NAME);
    if (p_name == NULL) {
        return STATE_SYS_DEPEND_MALLOC_FAILED;
    }
    memset(p_name, 0, name_len + 1);
    memcpy(p_name, p_open, name_len);
    *level_name = p_name;

    return STATE_SUCCESS;
}

//                (char *) msg->data.pub.payload,
//                msg->data.pub.payload_len,
//                &recv.data.property_set.msg_id,
//                &recv.data.property_set.params,
//                &recv.data.property_set.data_len

/**
 * @brief 解析属性设置请求
 * @param[in] payload 消息负载
 * @param[in] payload_len 消息负载长度
 * @param[out] msg_id 消息标识符
 * @param[out] data 参数
 * @param[out] data_len 参数长度
 * @return int32_t 返回执行结果
 */
static int32_t _dm_parse_blink_report(const char *payload, uint32_t payload_len, uint64_t *msg_id, char **data,
                                      uint32_t *data_len, uint8_t *ack) {
    char *value = NULL;
    uint32_t value_len = 0;
    int32_t res = STATE_SUCCESS;

    //const char *input：输入的 JSON 字符串。
    //uint32_t input_len：输入 JSON 字符串的长度。
    //const char *key：要查找的键（key）。
    //uint32_t key_len：要查找的键的长度。
    //char **value：输出参数，用于存储找到的值的指针。
    //uint32_t *value_len：输出参数，用于存储找到的值的长度
    if ((res = core_json_value((char *) payload, payload_len, BLINK_JSON_MSG_ID,
                               strlen(BLINK_JSON_MSG_ID), &value, &value_len)) < 0 ||
        ((res = core_str2uint64(value, value_len, msg_id)) < 0)) {
        printf("BLINK_JSON_MSG_ID core_json_value failed with error code: %" PRId32 "\n", res);
        return res;
    }
    if ((res = core_json_value((char *) payload, payload_len, BLINK_JSON_SYS_ACK,
                               strlen(BLINK_JSON_SYS_ACK), &value, &value_len)) < 0 ||
        ((res = core_str2uint8(value, value_len, ack)) < 0)) {
        printf("BLINK_JSON_SYS_ACK core_json_value failed with error code: %" PRId32 "\n", res);
        return res;
    }

    if ((res = core_json_value(
            (char *) payload, payload_len, BLINK_JSON_DATA,
            strlen(BLINK_JSON_DATA), &value, &value_len)) < 0) {
//        printf("core_json_value failed with error code: %ld\n", res);
        printf("BLINK_JSON_DATA core_json_value failed with error code: %" PRId32 "\n", res);
        return res;
    }
    *data = value;
    *data_len = value_len;


    return res;
}

/*---------- 函数类型分隔线--------------*/
/* --- 4.1 以下为 业务消息 接收函数  --- */
//解析 属性上报-云端响应 下行消息
static void _dm_recv_property_report_reply_handler(void *handle, const bo_mqtt_recv_t *msg, void *userdata) {

    dm_handle_t *dm_handle = (dm_handle_t *) userdata;
    bo_dm_recv_t recv;
    char *value = NULL;
    uint32_t value_len = 0;
    int32_t res = STATE_SUCCESS;

    if (NULL == dm_handle->recv_handler) {
        return;
    }

    /* construct recv message */
    memset(&recv, 0, sizeof(bo_dm_recv_t));
    recv.type = BO_DMRECV_PROPERTY_REPORT_REPLY;

    core_log(dm_handle->sysdep, STATE_DM_LOG_RECV, "DM recv property report reply\n");

    do {
        if (_dm_get_topic_level(dm_handle->sysdep, msg->data.pub.topic, msg->data.pub.topic_len, 1, &recv
                .product_key) < 0 ||
            _dm_get_topic_level(dm_handle->sysdep, msg->data.pub.topic, msg->data.pub.topic_len, 2, &recv
                    .device_name) < 0) {
            break;  /* must be malloc failed */
        }

        if ((core_json_value((char *) msg->data.pub.payload, msg->data.pub.payload_len, BLINK_JSON_MSG_ID,
                             strlen(BLINK_JSON_MSG_ID), &value, &value_len)) < 0 ||
            (core_str2uint64(value, value_len, &recv.data.property_report_reply.msg_id)) < 0 ||
            (core_json_value((char *) msg->data.pub.payload, msg->data.pub.payload_len, BLINK_JSON_TIME,
                             strlen(BLINK_JSON_TIME), &value, &value_len)) < 0 ||
            (core_str2uint64(value, value_len, &recv.data.property_report_reply.timestamp_ms)) < 0 ||
            (core_json_value((char *) msg->data.pub.payload, msg->data.pub.payload_len, BLINK_JSON_CODE,
                             strlen(BLINK_JSON_CODE), &value, &value_len) < 0 ||
             (core_str2uint(value, value_len, &recv.data.property_report_reply.code)) < 0)) {

            printf("core_json_value failed with error code: %" PRId32 "\n", res);
            core_log(dm_handle->sysdep, SATAE_DM_LOG_PARSE_RECV_MSG_FAILED,
                     "DM parse property report reply failed\n");
            break;
        }

//        res = core_json_value((char *)msg->data.pub.payload, msg->data.pub.payload_len,
//                              ALINK_JSON_KEY_MESSAGE, strlen(ALINK_JSON_KEY_MESSAGE),
//                              &recv.data.property_report_reply.message,
//                              &recv.data.property_report_reply.message_len);
//        if(res != STATE_SUCCESS) {
//            recv.data.property_report_reply.message = NULL;
//            recv.data.property_report_reply.message_len = 0;
//        }

        _append_diag_data(dm_handle, DM_DIAG_MSG_TYPE_REPLY, recv.data.property_report_reply.msg_id);
        //#j 调用接收处理函数，将解析后的消息传递给用户定义的回调函数
        dm_handle->recv_handler(dm_handle, &recv, dm_handle->userdata);
    } while (0);

    DM_FREE(recv.product_key);
    DM_FREE(recv.device_name);
}

// 解析 属性设置-云端下发 下行消息：使用_dm_parse_blink_report函数解析（只有云端下发 下行消息才会使用_dm_parse_blink_report函数解析）
// 解析 属性设置-云端下发 下行消息：写入&recv,，然后调用 core_sdk_esp32c3.c的mod_dm_recv_handler函数（默认消息处理函数）
static void _dm_recv_property_set_handler(void *handle, const bo_mqtt_recv_t *msg, void *userdata) {
    dm_handle_t *dm_handle = (dm_handle_t *) userdata;
    bo_dm_recv_t recv;

    if (NULL == dm_handle->recv_handler) {
        return;
    }

    /* construct recv message */
    memset(&recv, 0, sizeof(bo_dm_recv_t));
    recv.type = BO_DMRECV_PROPERTY_SET;

    core_log(dm_handle->sysdep, STATE_DM_LOG_RECV, "DM recv property set\n");

    do {
        if (_dm_get_topic_level(dm_handle->sysdep, msg->data.pub.topic,
                                msg->data.pub.topic_len, 1,
                                &recv.product_key) < 0 ||
            _dm_get_topic_level(dm_handle->sysdep, msg->data.pub.topic,
                                msg->data.pub.topic_len, 2,
                                &recv.device_name) < 0) {
            break; /* must be malloc failed */
        }

//解析属性设置请求
        if ((_dm_parse_blink_report(
                (char *) msg->data.pub.payload, msg->data.pub.payload_len,
                &recv.data.property_set.msg_id, &recv.data.property_set.data,
                &recv.data.property_set.data_len, &recv.data.property_set.sys.ack)) < 0) {

            core_log(dm_handle->sysdep, SATAE_DM_LOG_PARSE_RECV_MSG_FAILED,
                     "DM parse property set failed\n");
            break;
        }
        dm_handle->recv_handler(dm_handle, &recv,
                                dm_handle->userdata); //调用 core_sdk_esp32c3.c的mod_dm_recv_handler函数（默认消息处理函数）
//        printf("dm_handle->recv_handler(dm_handle, &recv, dm_handle->userdata);\n"); //#j调试代码
    } while (0);

    DM_FREE(recv.product_key);
    DM_FREE(recv.device_name);
}

//解析 事件上报-云端响应 下行消息
static void _dm_recv_event_report_reply_handler(void *handle, const bo_mqtt_recv_t *msg, void *userdata) {
    dm_handle_t *dm_handle = (dm_handle_t *) userdata;
    bo_dm_recv_t recv;
    char *value = NULL;
    uint32_t value_len = 0;
//    int32_t res = STATE_SUCCESS;

    if (NULL == dm_handle->recv_handler) {
        return;
    }

    /* construct recv message */
    memset(&recv, 0, sizeof(bo_dm_recv_t));
    recv.type = BO_DMRECV_EVENT_REPORT_REPLY;

    core_log(dm_handle->sysdep, STATE_DM_LOG_RECV, "DM recv event report reply\n");

    do {
        if (_dm_get_topic_level(dm_handle->sysdep, msg->data.pub.topic, msg->data.pub.topic_len, 1, &recv
                .product_key) < 0 ||
            _dm_get_topic_level(dm_handle->sysdep, msg->data.pub.topic, msg->data.pub.topic_len, 2, &recv
                    .device_name) < 0) {
            break;  /* must be malloc failed */
        }

        if ((core_json_value((char *) msg->data.pub.payload, msg->data.pub.payload_len,
                             BLINK_JSON_MSG_ID, strlen(BLINK_JSON_MSG_ID), &value, &value_len)) < 0 ||
            (core_str2uint64(value, value_len, &recv.data.event_report_reply.msg_id)) < 0 ||
            (core_json_value((char *) msg->data.pub.payload, msg->data.pub.payload_len,
                             BLINK_JSON_TIME, strlen(BLINK_JSON_TIME), &value, &value_len)) < 0 ||
            (core_str2uint(value, value_len, &recv.data.event_report_reply.code)) < 0 ||
            (core_json_value((char *) msg->data.pub.payload, msg->data.pub.payload_len,
                             BLINK_JSON_CODE, strlen(BLINK_JSON_CODE), &value, &value_len) < 0 ||
             (core_str2uint(value, value_len, &recv.data.property_report_reply.code)) < 0)) {

            core_log(dm_handle->sysdep, SATAE_DM_LOG_PARSE_RECV_MSG_FAILED, "DM parse event report reply failed\n");
            break;
        }

//        res = core_json_value((char *) msg->data.pub.payload, msg->data.pub.payload_len,
//                              ALINK_JSON_KEY_MESSAGE, strlen(ALINK_JSON_KEY_MESSAGE),
//                              &recv.data.event_report_reply.message,
//                              &recv.data.event_report_reply.message_len);
//        if (res != STATE_SUCCESS) {
//            recv.data.event_report_reply.message = NULL;
//            recv.data.event_report_reply.message_len = 0;
//        }

        _append_diag_data(dm_handle, DM_DIAG_MSG_TYPE_REPLY, recv.data.event_report_reply.msg_id);
        dm_handle->recv_handler(dm_handle, &recv, dm_handle->userdata);
    } while (0);

    DM_FREE(recv.product_key);
    DM_FREE(recv.device_name);
}

//解析异步服务调用下发消息：使用_dm_parse_blink_report函数解析（只有云端下发 下行消息才会使用_dm_parse_blink_report函数解析）
static void _dm_recv_async_service_invoke_handler(void *handle, const bo_mqtt_recv_t *msg, void *userdata) {
    dm_handle_t *dm_handle = (dm_handle_t *) userdata;
    bo_dm_recv_t recv;

    if (NULL == dm_handle->recv_handler) {
        return;
    }

    memset(&recv, 0, sizeof(bo_dm_recv_t));
    recv.type = BO_DMRECV_ASYNC_SERVICE_INVOKE;

    core_log(dm_handle->sysdep, STATE_DM_LOG_RECV, "DM recv async service invoke\n");

    do {
        if (_dm_get_topic_level(dm_handle->sysdep, msg->data.pub.topic, msg->data.pub.topic_len, 1, &recv
                .product_key) < 0 ||
            _dm_get_topic_level(dm_handle->sysdep, msg->data.pub.topic, msg->data.pub.topic_len, 2, &recv
                    .device_name) < 0) {
            break;
        }

        if ((_dm_parse_blink_report((char *) msg->data.pub.payload, msg->data.pub.payload_len,
                                    &recv.data.async_service_invoke.msg_id,
                                    &recv.data.async_service_invoke.data,
                                    &recv.data.async_service_invoke.data_len,
                                    &recv.data.async_service_invoke.sys.ack)) < 0) {

            core_log(dm_handle->sysdep, SATAE_DM_LOG_PARSE_RECV_MSG_FAILED,
                     "DM parse async servicey failed\n");
            break;
        }

        dm_handle->recv_handler(dm_handle, &recv, dm_handle->userdata);
    } while (0);

    DM_FREE(recv.product_key);
    DM_FREE(recv.device_name);
}

static void _dm_recv_ota_upgrade_handler(void *handle, const bo_mqtt_recv_t *msg, void *userdata) {}
/* --- 4.1 以上为 业务消息 接收函数  --- */

/* --- 4 以上为 接收函数  --- */

/**
 * @brief MQTT事件处理函数
 * @details 该函数处理与MQTT相关的事件，例如反初始化事件。
 * @param[in] context 数据模型句柄上下文
 * @param[in] event MQTT事件（未使用）
 * @param[in] core_event 核心MQTT事件
 */
static void _dm_core_mqtt_process_handler(void *context, bo_mqtt_event_t *event, core_mqtt_event_t *core_event) {
    // 将上下文转换为数据模型句柄
    dm_handle_t *dm_handle = (dm_handle_t *) context;

    // 检查核心MQTT事件是否为NULL
    if (core_event != NULL) {
        // 根据事件类型进行处理
        switch (core_event->type) {
            case CORE_MQTTEVT_DEINIT: {
                // 如果是MQTT反初始化事件，将MQTT句柄置为NULL
                dm_handle->mqtt_handle = NULL;
                return;
            }
            default: {
                // 其他事件类型暂不处理
            }
                break;
        }
    }
}

/**
 * @brief  配置 MQTT 操作处理程序,它将 _dm_core_mqtt_process_handler 函数设置为
 * MQTT 操作处理程序，以便在 MQTT 事件发生时调用该处理程序。
 * @param dm_handle 数据模型句柄
 * @param option 操作选项
 * @return
 */
static int32_t _dm_core_mqtt_operate_process_handler(dm_handle_t *dm_handle, core_mqtt_option_t option) {
    core_mqtt_process_data_t process_data;

    memset(&process_data, 0, sizeof(core_mqtt_process_data_t));
    process_data.handler = _dm_core_mqtt_process_handler;
    process_data.context = dm_handle;

    return core_mqtt_setopt(dm_handle->mqtt_handle, option, &process_data);
}

/* 初始化data-model实例 */
void *bo_dm_init(void) {
    bo_sysdep_portfile_t *sysdep = bo_sysdep_get_portfile();
    dm_handle_t *dm_handle = NULL;

    if (NULL == sysdep) {
        return NULL;
    }

    dm_handle =
            sysdep->core_sysdep_malloc(sizeof(dm_handle_t), DATA_MODEL_MODULE_NAME);
    if (NULL == dm_handle) {
        return NULL;
    }

    memset(dm_handle, 0,
           sizeof(dm_handle_t)); // 将 dm_handle 所指向的内存区域全部初始化为 0
    dm_handle->sysdep = sysdep; // 将 dm_handle->sysdep 指向 sysdep
    dm_handle->post_reply = 1;  // 将 dm_handle->post_reply 设置为1，云端在接收到消息后需要发送回复消息给设备

    core_global_init(sysdep);
    return dm_handle;
}

/* 设置data-model参数 */
int32_t bo_dm_setopt(void *handle, bo_dm_option_t option, void *data) {
    dm_handle_t *dm_handle;
    int32_t res = STATE_SUCCESS;

    if (NULL == handle || NULL == data) {
        return STATE_USER_INPUT_NULL_POINTER;
    }
    if (option >= BO_DMOPT_MAX) {
        return STATE_USER_INPUT_OUT_RANGE;
    }

    dm_handle = (dm_handle_t *) handle;

    switch (option) {
        // 设置 MQTT 实例句柄。具体来说，它将数据模型模块与 MQTT
        // 实例关联起来，并配置相应的主题映射，以便处理 MQTT 消息。
        case BO_DMOPT_MQTT_HANDLE: {
            dm_handle->mqtt_handle = data;
            /* setup mqtt topic mapping */
            /*
             * 将数据模型模块的接收主题映射到 MQTT 实例中。
             * 具体来说，它会遍历 g_dm_recv_topic_mapping 数组中的每个主题，并将其添加到
             * MQTT 实例的主题映射中，以便处理相应的 MQTT 消息。
             */
            res = _dm_setup_topic_mapping(data, dm_handle);
            if (res >= STATE_SUCCESS) {
                res = _dm_core_mqtt_operate_process_handler(
                        dm_handle, CORE_MQTTOPT_APPEND_PROCESS_HANDLER);
            }
        }
            break;
        case BO_DMOPT_RECV_HANDLER: {
            // 设置dm_handle的MQTT消息接收处理函数
            dm_handle->recv_handler = (bo_dm_recv_handler_t) data;
        }
            break;
        case BO_DMOPT_USERDATA: {
            dm_handle->userdata = data;
        }
            break;
        case BO_DMOPT_POST_REPLY: {
            dm_handle->post_reply = *(uint8_t *) data;
        }
            break;
        default:
            break;
    }

    return res;
}

/* @brief 订阅数据模型相关的 MQTT 主题*/
int32_t bo_sub_topic_mapping(void *mqtt_handle, void *dm_handle, const char *product_key, const char
*device_name) {
    uint32_t i = 0;
    int32_t res = STATE_SUCCESS;
    char topic[256];

    for (i = 0; i < sizeof(g_dm_recv_topic_mapping) / sizeof(dm_recv_topic_map_t); i++) {
        const char *template = g_dm_recv_topic_mapping[i].topic;
        char *pos;

        // 复制模板字符串到 topic
        strcpy(topic, template);

        // 替换第一个 `+`
        pos = strstr(topic, "+");
        if (pos != NULL) {
            memmove(pos + strlen(product_key), pos + 1, strlen(pos + 1) + 1);
            memcpy(pos, product_key, strlen(product_key));
        }

        // 替换第二个 `+`
        pos = strstr(topic, "+");
        if (pos != NULL) {
            memmove(pos + strlen(device_name), pos + 1, strlen(pos + 1) + 1);
            memcpy(pos, device_name, strlen(device_name));
        }
        // 打印订阅的主题
//        printf("Subscribe topic : %s\n", topic);
//        printf("recv fun :%s\n", g_dm_recv_topic_mapping[i].func);
        // 订阅主题
        //经验：订阅主题无需指定回调函数，因为在 _dm_setup_topic_mapping 函数中已经将回调函数映射到了 MQTT 实例中。
        res = aiot_mqtt_sub(mqtt_handle, topic, NULL, 1, dm_handle);
//        res = aiot_mqtt_sub(mqtt_handle, topic, g_dm_recv_topic_mapping[i].func, 1, dm_handle);
        if (res < 0) {
            break;
        }
    }
    return res;
}

/* 向云端发送 业务消息 */
int32_t bo_dm_send(void *handle, const bo_dm_msg_t *msg, uint64_t *msgid) {
//    printf("%s line %d : bo_dm_send begin !!!  \n", __FILE_NAME__, __LINE__); //#j调试代码
//    LOGD_DEBUG("SEND_MSG","bo_dm_send started."); //#j调试代码
    dm_handle_t *dm_handle = (dm_handle_t *) handle;
    char *topic = NULL;
    int32_t res = STATE_SUCCESS;

    if (NULL == handle || NULL == msg) {  //检查传入的 handle 和 msg 是否为空指针
        return STATE_USER_INPUT_NULL_POINTER;
    }

    //检查传入的 msg 的类型是否超出有效范围。
    // 如果 msg->type 大于或等于 BO_DMMSG_MAX，
    // 则返回错误码 STATE_USER_INPUT_OUT_RANGE，
    // 表示用户输入超出范围。这样可以确保 msg->type
    // 在有效的消息类型范围内，防止后续处理时出现错误。
    if (msg->type >= BO_DMMSG_MAX) {
        return STATE_USER_INPUT_OUT_RANGE;
    }

    if (NULL == dm_handle->mqtt_handle) {
        return STATE_DM_MQTT_HANDLE_IS_NULL;
    }

    //1.判断：根据消息类型和设备信息，生成用于发送的 MQTT 主题字符串
    res = _dm_prepare_send_topic(dm_handle, msg, &topic);
    if (res < 0) {
        return res;
    }

//    printf("%s line %d : topic = %s \n", __FILE_NAME__, __LINE__, topic); //#j调试代码

    //2.执行：根据消息类型，调用该类型消息对应的发送函数
    res = g_dm_send_topic_mapping[msg->type].func(dm_handle, topic, msg, msgid);

    // 释放为 MQTT 主题字符串分配的内存
    dm_handle->sysdep->core_sysdep_free(topic);
//    printf("%s line %d :   res = %ld \n", __FILE_NAME__, __LINE__, res); //#j调试代码
    return res;
}

/* 销毁data-model实例, 释放资源 */
int32_t bo_dm_deinit(void **p_handle) {
    dm_handle_t *dm_handle = NULL;
    bo_sysdep_portfile_t *sysdep = NULL;
    uint8_t i = 0;

    if (NULL == p_handle || NULL == *p_handle) {
        return STATE_USER_INPUT_NULL_POINTER;
    }

    dm_handle = *p_handle;
    sysdep = dm_handle->sysdep;
    *p_handle = NULL;

    _dm_core_mqtt_operate_process_handler(dm_handle,
                                          CORE_MQTTOPT_REMOVE_PROCESS_HANDLER);

    /* remove mqtt topic mapping */
    for (i = 0; i < sizeof(g_dm_recv_topic_mapping) / sizeof(dm_recv_topic_map_t);
         i++) {
        bo_mqtt_topic_map_t topic_mapping;
        memset(&topic_mapping, 0, sizeof(bo_mqtt_topic_map_t));
        topic_mapping.topic = g_dm_recv_topic_mapping[i].topic;
        topic_mapping.handler = g_dm_recv_topic_mapping[i].func;

        bo_mqtt_setopt(dm_handle->mqtt_handle, BO_MQTTOPT_REMOVE_TOPIC_MAP,
                       &topic_mapping);
    }

    sysdep->core_sysdep_free(dm_handle);

    core_global_deinit(sysdep);
    return STATE_SUCCESS;
}
