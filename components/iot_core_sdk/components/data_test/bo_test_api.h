/**
 * @file bo_test_api.h
 * @brief 数据测试模块头文件, 提供了测试数据格式的上云能力, 包括WIFI详细信息上报、WIFI信号质量上报、WIFI配置信息上报、WIFI测试结果上报
 * @date 2020-01-20
 *
 * @copyright Copyright (C) 2023-2030
 *
 * @details
 *
 *
 */

#ifndef __BO_TEST_API_H__
#define __BO_TEST_API_H__

#define BO_TEST_MSG_TYPE_BASE 100

/* ------------2 j- 发布主题 相关消息定义  开始------------------------- */

/* ------------2.2 j- 测试消息定义 开始------------------------- */
/**
 * @brief 测试消息类型枚举
 *
 * @details 包括 WIFI 信息相关的消息类型，用于测试和上报信号质量等数据。
 */
typedef enum {
    /**
     * @brief  WIFI详细信息上报
     * 包含 WIFI 的 SSID、RSSI、信道、发射功率等信息
     */
    BO_TESTMSG_WIFI_DETAILS_REPORT= BO_TEST_MSG_TYPE_BASE, // WIFI详细信息上报

    /**
     * @brief WIFI信号质量上报
     * 包含 WIFI的 RSSI、信道、发射功率等信息
     */
    BO_TESTMSG_WIFI_SIGNAL_REPORT, // WIFI信号质量上报

    /**
     * @brief WIFI配置信息上报
     * 包含 WIFI的 SSID、加密类型等信息
     */
    BO_TESTMSG_WIFI_CONFIG_REPORT, // WIFI配置信息上报

    /**
     * @brief WIFI 测试结果上报
     * 包含 WIFI测试的结果数据
     */
    BO_TESTMSG_WIFI_TEST_RESULT_REPORT, // WIFI测试结果上报

    /**
     * @brief 消息数量最大值, 不可用作消息类型
     */
    BO_TESTMSG_TEST_MAX, // 测试消息类型最大值
} bo_test_msg_type_t;

/**
 * @brief WIFI详细信息上报消息结构体
 */
typedef struct {
    /**
     * @brief 字符串形式的JSON结构体, <b>必须以结束符'\0'结尾</b>.
     * 包含用户要上报的WIFI详细信息上报数据,
     */
    char *data;
} bo_test_msg_wifi_details_report_t;

/**
 * @brief WIFI信号质量上报消息结构体
 */
typedef struct {
    /**
     * @brief 字符串形式的JSON结构体, <b>必须以结束符'\0'结尾</b>.
     * 包含用户要上报的WIFI信号质量数据, 如<i>"{\"rssi\":-70, \"channel\":6, \"tx_power\":20}"</i>
     */
    char *data;
} bo_test_msg_wifi_signal_report_t;

/**
 * @brief WIFI配置信息上报消息结构体
 */
typedef struct {
    /**
     * @brief 字符串形式的JSON结构体, <b>必须以结束符'\0'结尾</b>.
     * 包含用户要上报的WIFI配置信息数据, 如<i>"{\"ssid\":\"MyWiFi\", \"encryption\":\"WPA2\"}"</i>
     */
    char *data;
} bo_test_msg_wifi_config_report_t;

/**
 * @brief WIFI测试结果上报消息结构体
 */
typedef struct {
    /**
     * @brief 字符串形式的JSON结构体, <b>必须以结束符'\0'结尾</b>.
     * 包含用户要上报的WIFI测试结果数据, 如<i>"{\"test_result\":\"success\", \"rssi\":-70}"</i>
     */
    char *data;
} bo_test_msg_wifi_test_result_report_t;

/**
 * @brief 测试消息的通用结构体
 */
typedef struct {
    /**
 * @brief 消息所属设备的product_key,
 * 若为NULL则使用通过bo_dm_setopt配置的product_key\n 在网关子设备场景下,
 * 可通过指定为子设备的product_key来发送子设备的消息到云端
 */
    char *product_key;
    /**
     * @brief 消息所属设备的device_name,
     * 若为NULL则使用通过bo_dm_setopt配置的device_name\n 在网关子设备场景下,
     * 可通过指定为子设备的product_key来发送子设备的消息到云端
     */
    char *device_name;
    bo_test_msg_type_t type; // 消息类型
    union {
        bo_test_msg_wifi_details_report_t wifi_details_report;
        bo_test_msg_wifi_signal_report_t wifi_signal_report;
        bo_test_msg_wifi_config_report_t wifi_config_report;
        bo_test_msg_wifi_test_result_report_t wifi_test_result_report;
    } data; // 消息数据
} bo_test_msg_t;

/* ------------2.2 j- 测试消息定义 结束------------------------- */
/* ------------2 j- 发布主题 相关消息定义  结束-------------------------- */
/* ------------3 j- 订阅主题 接收相关的消息定义  开始------------------------- */



/* ------------3 j- 订阅主题 接收相关的消息定义  结束------------------------------------------ */









#endif
