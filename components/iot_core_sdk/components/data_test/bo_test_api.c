/**
 * @file bo_test_api.c
 * @brief 数据测试模块接口实现文件, 包含了支持数据测试通信的所有接口实现
 * @date 2025-06-24
 *
 * @copyright Copyright (C) 2023-2030
 *
 */

#include <stdio.h>
#include <inttypes.h>
#include <esp_random.h>
#include "test_private.h"

#include "utils.h"  //j
#include "cJSON.h"  //j
#include "bo_test_api.h"

/* --- 1 以下为函数声明 --- */
/* --- 1.1.2 以下为 测试消息 发送函数声明  --- */
static int32_t
_test_send_wifi_details_report(dm_handle_t *handle, const char *topic, const bo_dm_msg_t *msg, uint64_t *msgid);

static int32_t
_test_send_wifi_signal_report(dm_handle_t *handle, const char *topic, const bo_dm_msg_t *msg, uint64_t *msgid);

static int32_t
_test_send_wifi_config_report(dm_handle_t *handle, const char *topic, const bo_dm_msg_t *msg, uint64_t *msgid);

static int32_t
_test_send_wifi_test_result_report(dm_handle_t *handle, const char *topic, const bo_dm_msg_t *msg, uint64_t *msgid);
/* --- 1.1.2 以上为 测试消息 发送函数声明  --- */
/* --- 1 以上为函数声明 --- */

// 定义发送主题映射数组，用于将 测试消息 类型与对应的 MQTT 主题和发送函数关联起来
static const dm_send_topic_map_t g_test_send_topic_mapping[BO_TESTMSG_TEST_MAX] = {
        {"/%s/%s/user/test/wifi/details/report", // Wi-Fi 详细信息上报
                _test_send_wifi_details_report},
        {"/%s/%s/user/test/wifi/signal/report", // Wi-Fi 信号质量上报
                _test_send_wifi_signal_report},
        {"/%s/%s/user/test/wifi/config/report", // Wi-Fi 配置信息上报
                _test_send_wifi_config_report},
        {"/%s/%s/user/test/wifi/test_result/report", // Wi-Fi 测试结果上报
                _test_send_wifi_test_result_report},
};
// 定义接收主题映射数组，用于将 MQTT 主题与 测试消息 对应的回调函数关联
static const dm_recv_topic_map_t g_test_recv_topic_mapping[] = {
        {
                "/+/+/user/test/wifi/details/report_reply", // 云端对 Wi-Fi 详细信息上报的回复
                _test_recv_wifi_details_report_reply_handler,
        },
        {
                "/+/+/user/test/wifi/signal/report_reply", // 云端对 Wi-Fi 信号质量上报的回复
                _test_recv_wifi_signal_report_reply_handler,
        },
        {
                "/+/+/user/test/wifi/config/report_reply", // 云端对 Wi-Fi 配置信息上报的回复
                _test_recv_wifi_config_report_reply_handler,
        },
        {
                "/+/+/user/test/wifi/test_result/report_reply", // 云端对 Wi-Fi 测试结果上报的回复
                _test_recv_wifi_test_result_report_reply_handler,
        },
};

/**
 * @brief 根据测试消息类型和设备信息，生成用于发送的 MQTT 主题字符串
 * @param[in] dm_handle 数据模型句柄
 * @param[in] msg 测试消息结构体，包含消息类型和设备信息
 * @param[out] topic 生成的 MQTT 主题字符串指针的指针
 * @return int32_t 返回执行结果
 */
static int32_t _test_prepare_send_topic(dm_handle_t *dm_handle, const bo_test_msg_t *msg, char **topic) {
    char *src[4];
    uint8_t src_count = 0;
    char *pk = NULL;
    char *dn = NULL;

    // 检查 product_key 和 device_name 是否存在
    if (NULL == msg->product_key && NULL == core_mqtt_get_product_key(dm_handle->mqtt_handle)) {
        return STATE_USER_INPUT_MISSING_PRODUCT_KEY;
    }
    if (NULL == msg->device_name && NULL == core_mqtt_get_device_name(dm_handle->mqtt_handle)) {
        return STATE_USER_INPUT_MISSING_DEVICE_NAME;
    }

    // 获取 product_key 和 device_name
    pk = (msg->product_key != NULL) ? msg->product_key : core_mqtt_get_product_key(dm_handle->mqtt_handle);
    dn = (msg->device_name != NULL) ? msg->device_name : core_mqtt_get_device_name(dm_handle->mqtt_handle);

    // 根据消息类型设置 src 数组
    switch (msg->type) {
        case BO_TESTMSG_WIFI_DETAILS_REPORT: {
            src[0] = pk;
            src[1] = dn;
            src_count = 2;
        }
            break;
        case BO_TESTMSG_WIFI_SIGNAL_REPORT: {
            src[0] = pk;
            src[1] = dn;
            src_count = 2;
        }
            break;
        case BO_TESTMSG_WIFI_CONFIG_REPORT: {
            src[0] = pk;
            src[1] = dn;
            src_count = 2;
        }
            break;
        case BO_TESTMSG_WIFI_TEST_RESULT_REPORT: {
            src[0] = pk;
            src[1] = dn;
            src_count = 2;
        }
            break;
        default:
            return STATE_USER_INPUT_OUT_RANGE;
    }

    // 格式化生成 MQTT 主题字符串
    return core_sprintf(dm_handle->sysdep, topic,
                        g_test_send_topic_mapping[msg->type].topic, src, src_count,
                        DATA_MODEL_MODULE_NAME);
}

/* --- 2 以下为 基础函数  --- */
/* --- 2.2 以下为 测试消息 基础函数  --- */
static int32_t _test_send_blink_report(dm_handle_t *handle, const char *topic, char *data, uint64_t *msgid) {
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
    if (msgid == NULL) {
        uint64_t temp_msgid = gen_unique_msgid(handle->sysdep); // 生成唯一消息ID
        msgid = &temp_msgid; // 将生成的消息ID赋值给msgid
    }

    time = get_millisecond_timestamp();
    core_uint642str(*msgid, msgid_string, NULL);
    core_uint642str(time, time_string, NULL);

    printf("%s line %d : [TEST] msgid = %llu, Current time = %llu, data = %s \n", __FILE_NAME__, __LINE__, *msgid, time,
           data);

    // 添加诊断数据
    _append_diag_data(handle, DM_DIAG_MSG_TYPE_TEST, *msgid);

    src[0] = msgid_string;
    src[1] = time_string;
    src[2] = data;
    src[3] = (0 == handle->post_reply) ? "0" : "1"; // 0表示不需要云端回复，1表示需要云端回复

    // 格式化测试消息的 payload
    res = core_sprintf(handle->sysdep, &payload, TEST_BLINK_REPORT_FMT, src, sizeof(src) / sizeof(char *),
                       DATA_MODEL_MODULE_NAME);
    if (res < 0) {
        return res;
    }

    // 通过 MQTT 发布测试消息
    res = aiot_mqtt_pub(handle->mqtt_handle, (char *) topic, (uint8_t *) payload, strlen(payload), 0);
    handle->sysdep->core_sysdep_free(payload);

    return res;
}
/* --- 2.2 以上为 测试消息 基础函数  --- */

/* --- 2 以上为 基础函数  --- */
/* --- 3 以下为 发送函数  --- */

/* --- 3.2 以下为 测试消息 发送函数  --- */
/**
 * @brief Wi-Fi 详细信息上报
 * @param[in] handle 数据模型句柄
 * @param[in] topic MQTT 主题字符串
 * @param[in] msg 消息结构体，包含消息类型和设备信息
 * @return int32_t 返回执行结果，>=0 表示成功，<0 表示失败
 */
static int32_t
_test_send_wifi_details_report(dm_handle_t *handle, const char *topic, const bo_dm_msg_t *msg, uint64_t *msgid) {
    printf("Parameters - handle: %p, topic: %s, msg: %p\n", handle, topic, msg);//#j调试代码
    return _dm_send_blink_report(handle, topic, msg->data.property_report.data, msgid);
}

static int32_t
_test_send_wifi_signal_report(dm_handle_t *handle, const char *topic, const bo_dm_msg_t *msg, uint64_t *msgid) {
    printf("Parameters - handle: %p, topic: %s, msg: %p\n", handle, topic, msg);//#j调试代码
    return _dm_send_blink_report(handle, topic, msg->data.property_report.data, msgid);
}

static int32_t
_test_send_wifi_config_report(dm_handle_t *handle, const char *topic, const bo_dm_msg_t *msg, uint64_t *msgid) {
    printf("Parameters - handle: %p, topic: %s, msg: %p\n", handle, topic, msg);//#j调试代码
    return _dm_send_blink_report(handle, topic, msg->data.property_report.data, msgid);
}

static int32_t
_test_send_wifi_test_result_report(dm_handle_t *handle, const char *topic, const bo_dm_msg_t *msg, uint64_t *msgid) {
    printf("Parameters - handle: %p, topic: %s, msg: %p\n", handle, topic, msg);//#j调试代码
    return _dm_send_blink_report(handle, topic, msg->data.property_report.data, msgid);
}
/* --- 3.2 以上为 测试消息 发送函数  --- */
/* --- 3 以上为 发送函数  --- */

/* --- 4 以下为 接收函数  --- */
/* --- 4.2 以下为 测试消息 接收函数  --- */
static void _test_recv_wifi_details_report_reply_handlerr(void *handle, const bo_mqtt_recv_t *msg, void *userdata) {
}

static void _test_recv_wifi_signal_report_reply_handler(void *handle, const bo_mqtt_recv_t *msg, void *userdata) {
}

static void _test_recv_wifi_config_report_reply_handler(void *handle, const bo_mqtt_recv_t *msg, void *userdata) {
}

static void _test_recv_wifi_test_result_report_reply_handler(void *handle, const bo_mqtt_recv_t *msg, void *userdata) {
}

/* --- 4.2 以上为 测试消息 接收函数  --- */
/* --- 4 以上为 接收函数  --- */

/* 向云端发送 测试消息 */
int32_t bo_test_send(void *handle, const bo_test_msg_t *msg, uint64_t *msgid) {
    printf("%s line %d : bo_test_send begin !!!  \n", __FILE_NAME__, __LINE__); //#j调试代码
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
    if (msg->type >= BO_TESTMSG_TEST_MAX) {
        return STATE_USER_INPUT_OUT_RANGE;
    }

    if (NULL == dm_handle->mqtt_handle) {
        return STATE_DM_MQTT_HANDLE_IS_NULL;
    }

    //1.判断：根据消息类型和设备信息，生成用于发送的 MQTT 主题字符串
    res = _test_prepare_send_topic(dm_handle, (const bo_test_msg_t *) msg, &topic);
    if (res < 0) {
        return res;
    }

    printf("%s line %d : topic = %s \n", __FILE_NAME__, __LINE__, topic); //#j调试代码

    //2.执行：根据消息类型，调用该类型消息对应的发送函数
    res = g_test_send_topic_mapping[msg->type].func(dm_handle, topic, (const bo_dm_msg_t *) msg, msgid);

    // 释放为 MQTT 主题字符串分配的内存
    dm_handle->sysdep->core_sysdep_free(topic);
    printf("%s line %d :   res = %ld \n", __FILE_NAME__, __LINE__, res); //#j调试代码
    return res;
}
