#ifndef _CORE_MQTT_H_
#define _CORE_MQTT_H_

#if defined(__cplusplus)
extern "C" {
#endif

#include "core_stdinc.h"
#include "core_list.h"
#include "core_string.h"
#include "core_log.h"
#include "core_auth.h"
#include "core_global.h"
#include "core_diag.h"
#include "aiot_state_api.h"
#include "aiot_sysdep_api.h"
#include "aiot_mqtt_api.h"

/**
 *
 * MQTT3.1 Fixed Header
 * | Bit       |          7 ~ 4           |            3 ~ 0            |
 * | byte 1    | MQTT Control Packet Type | Flags specific to each Type |0
 * | byte 2... |             Remaining Length(1 ~ 4 bytes)              |
 *
 * MQTT3.1 UTF-8 Encoded Strings
 * | Bit       |                         7 ~ 0                          |
 * | byte 1    |                   String Length MSB                    |
 * | byte 2    |                   String Length LSB                    |
 * | byte 3... |              UTF-8 Encoded Character Data              |
 *
 */

#define CORE_MQTT_FIXED_HEADER_LEN                  (1) /* MQTT固定报头的长度 */
#define CORE_MQTT_REMAINLEN_MAXLEN                  (4) /* 剩余长度字段的最大字节数 */
#define CORE_MQTT_UTF8_STR_EXTRA_LEN                (2) /* UTF-8字符串的额外长度字段 */
#define CORE_MQTT_PACKETID_LEN                      (2) /* 数据包ID的长度 */
#define CORE_MQTT_REQUEST_QOS_LEN                   (1) /* 请求QoS字段的长度 */
#define CORE_MQTT_QOS0                              (0x00) /* QoS等级0 */
#define CORE_MQTT_QOS1                              (0x01) /* QoS等级1 */
#define CORE_MQTT_QOS_MAX                           (1) /* 最大QoS等级 */
#define CORE_MQTT_TOPIC_MAXLEN                      (128) /* 主题的最大长度 */
#define CORE_MQTT_PAYLOAD_MAXLEN                    (1024 * 1024 + 1) /* 有效载荷的最大长度 */

/* MQTT 3.1 Connect Packet */
#define CORE_MQTT_CONN_PKT_TYPE                     (0x10) /* 连接报文类型 */
#define CORE_MQTT_CONN_FIXED_HEADER_LEN             (CORE_MQTT_FIXED_HEADER_LEN) /* 固定报头长度 */
#define CORE_MQTT_CONN_REMAINLEN_MAXLEN             (CORE_MQTT_REMAINLEN_MAXLEN) /* 剩余长度的最大字节数 */
#define CORE_MQTT_CONN_PROTOCOL_NAME_LEN            (6) /* 协议名称字段的长度 */
#define CORE_MQTT_CONN_PROTOCOL_LEVEL_LEN           (1) /* 协议级别字段的长度 */
#define CORE_MQTT_CONN_CONNECT_FLAG_LEN             (1) /* 连接标志字段的长度 */
#define CORE_MQTT_CONN_KEEP_ALIVE_LEN               (2) /* 保活时间字段的长度 */
#define CORE_MQTT_CONN_FIXED_HEADER_TOTAL_LEN       (CORE_MQTT_CONN_FIXED_HEADER_LEN + \
        CORE_MQTT_CONN_REMAINLEN_MAXLEN + \
        CORE_MQTT_CONN_PROTOCOL_NAME_LEN + \
        CORE_MQTT_CONN_PROTOCOL_LEVEL_LEN + \
        CORE_MQTT_CONN_CONNECT_FLAG_LEN + \
        CORE_MQTT_CONN_KEEP_ALIVE_LEN) /* 连接报文固定报头的总长度 */
#define CORE_MQTT_CONN_REMAINLEN_FIXED_LEN          (CORE_MQTT_CONN_PROTOCOL_NAME_LEN + \
        CORE_MQTT_CONN_PROTOCOL_LEVEL_LEN + \
        CORE_MQTT_CONN_CONNECT_FLAG_LEN + \
        CORE_MQTT_CONN_KEEP_ALIVE_LEN) /* 连接报文剩余长度的固定部分 */

/* MQTT 3.1 Connect ACK Packet */
#define CORE_MQTT_CONNACK_PKT_TYPE                  (0x20) /* 连接确认报文类型 */
#define CORE_MQTT_CONNACK_FIXED_HEADER_LEN          (CORE_MQTT_FIXED_HEADER_LEN) /* 固定报头长度 */
#define CORE_MQTT_CONNACK_REMAINLEN_MAXLEN          (1) /* 剩余长度的最大字节数 */
#define CORE_MQTT_CONNACK_FLAGS_LEN                 (1) /* 标志字段的长度 */
#define CORE_MQTT_CONNACK_RETURN_CODE_LEN           (1) /* 返回码字段的长度 */
#define CORE_MQTT_CONNACK_FIXED_HEADER_TOTAL_LEN    (CORE_MQTT_CONNACK_FIXED_HEADER_LEN + \
        CORE_MQTT_CONNACK_REMAINLEN_MAXLEN + \
        CORE_MQTT_CONNACK_FLAGS_LEN + \
        CORE_MQTT_CONNACK_RETURN_CODE_LEN) /* 连接确认报文固定报头的总长度 */

#define CORE_MQTT_CONNACK_RCODE_ACCEPTED                            (0x00) /* 连接成功 */
#define CORE_MQTT_CONNACK_RCODE_UNACCEPTABLE_PROTOCOL_VERSION       (0x01) /* 不支持的协议版本 */
#define CORE_MQTT_CONNACK_RCODE_SERVER_UNAVAILABLE                  (0x02) /* 服务器不可用 */
#define CORE_MQTT_CONNACK_RCODE_BAD_USERNAME_PASSWORD               (0x03) /* 用户名或密码错误 */
#define CORE_MQTT_CONNACK_RCODE_NOT_AUTHORIZED                      (0x04) /* 未授权 */

#define CORE_MQTT_DYNREG_CONNACK_RCODE_ACCEPTED                     (0x00) /* 动态注册成功 */
#define CORE_MQTT_DYNREG_CONNACK_RCODE_IDENTIFIER_REJECTED          (0x02) /* 标识符被拒绝 */
#define CORE_MQTT_DYNREG_CONNACK_RCODE_SERVER_UNAVAILABLE           (0x03) /* 服务器不可用 */
#define CORE_MQTT_DYNREG_CONNACK_RCODE_BAD_USERNAME_PASSWORD        (0x04) /* 用户名或密码错误 */

/* MQTT 3.1 Disconnect Packet */
#define CORE_MQTT_DISCONNECT_PKT_TYPE               (0xE0) /* 断开连接报文类型 */

/* MQTT 3.1 Ping Request Packet */
#define CORE_MQTT_PINGREQ_PKT_TYPE                  (0xC0) /* PING请求报文类型 */

/* MQTT 3.1 Ping Response Packet */
#define CORE_MQTT_PINGRESP_PKT_TYPE                 (0xD0) /* PING响应报文类型 */
#define CORE_MQTT_PINGRESP_FIXED_HEADER_LEN         (CORE_MQTT_FIXED_HEADER_LEN) /* 固定报头长度 */
#define CORE_MQTT_PINGRESP_REMAINLEN_MAXLEN         (1) /* 剩余长度的最大字节数 */

/* MQTT 3.1 Publish Packet */
#define CORE_MQTT_PUBLISH_PKT_TYPE                  (0x30) /* 发布报文类型 */
#define CORE_MQTT_PUBLISH_TOPICLEN_LEN              (2) /* 主题长度字段的长度 */

/* MQTT 3.1 Publish ACK Packet */
#define CORE_MQTT_PUBACK_PKT_TYPE                   (0x40) /* 发布确认报文类型 */

/* MQTT 3.1 Subscribe Packet */
#define CORE_MQTT_SUB_PKT_TYPE                      (0x80) /* 订阅报文类型 */
#define CORE_MQTT_SUB_PKT_RESERVE                   (0x02) /* 订阅报文保留字段 */
#define CORE_MQTT_UNSUB_PKT_RESERVE                 (0x02) /* 取消订阅报文保留字段 */

/* MQTT 3.1 Subscribe ACK Packet */
#define CORE_MQTT_SUBACK_PKT_TYPE                   (0x90) /* 订阅确认报文类型 */

#define CORE_MQTT_SUBACK_RCODE_MAXQOS0              (0x00) /* 最大QoS等级0 */
#define CORE_MQTT_SUBACK_RCODE_MAXQOS1              (0x01) /* 最大QoS等级1 */
#define CORE_MQTT_SUBACK_RCODE_MAXQOS2              (0x02) /* 最大QoS等级2 */
#define CORE_MQTT_SUBACK_RCODE_FAILURE              (0x80) /* 订阅失败 */

/* MQTT 3.1 Unsubscribe Packet */
#define CORE_MQTT_UNSUB_PKT_TYPE                    (0xA0) /* 取消订阅报文类型 */

/* MQTT 3.1 Unsubscribe ACK Packet */
#define CORE_MQTT_UNSUBACK_PKT_TYPE                 (0xB0) /* 取消订阅确认报文类型 */
/* MQTT 3.1 unimplemented Packet */
#define CORE_MQTT_PUBREC_PKT_TYPE                   (0x50) // 表示 MQTT 协议中的 PUBREC 报文类型。PUBREC 报文是 QoS 2 消息流程中的第二步，用于确认接收到 PUBLISH 报文。
#define CORE_MQTT_PUBREL_PKT_TYPE                   (0x60) // 表示 MQTT 协议中的 PUBREL 报文类型。PUBREL 报文是 QoS 2 消息流程中的第三步，用于确认接收到 PUBREC 报文。
#define CORE_MQTT_PUBCOMP_PKT_TYPE                  (0x70) // 表示 MQTT 协议中的 PUBCOMP 报文类型。PUBCOMP 报文是 QoS 2 消息流程中的第四步，用于确认接收到 PUBREL 报文。

typedef struct {
    uint8_t *buffer;
    uint32_t len;
} core_mqtt_buff_t;

typedef struct {
    aiot_mqtt_recv_handler_t handler;
    void *userdata;
    struct core_list_head linked_node;
} core_mqtt_sub_handler_node_t;

/**
 * @brief MQTT订阅节点结构体
 *
 * 该结构体用于表示一个订阅节点，包含主题名称、链表节点以及处理函数列表。
 */
typedef struct {
    char *topic;                      /**< 订阅的主题名称 */
    struct core_list_head linked_node; /**< 链表节点，用于链接订阅节点 */
    struct core_list_head handle_list; /**< 处理函数列表，用于存储与该主题相关的处理函数 */
} core_mqtt_sub_node_t;

/**
 * @brief MQTT发布节点结构体
 *
 * 该结构体用于表示一个发布节点，包含数据包ID、数据包内容、长度、最后发送时间以及链表节点。
 */
typedef struct {
    uint16_t packet_id;               /**< 数据包ID */
    uint8_t *packet;                  /**< 数据包内容 */
    uint32_t len;                     /**< 数据包长度 */
    uint64_t last_send_time;          /**< 最后发送时间 */
    struct core_list_head linked_node; /**< 链表节点，用于链接发布节点 */
} core_mqtt_pub_node_t;

typedef enum {
    CORE_MQTTEVT_DEINIT
} core_mqtt_event_type_t;

typedef struct {
    core_mqtt_event_type_t type;
} core_mqtt_event_t;

typedef void (*core_mqtt_process_handler_t)(void *context, bo_mqtt_event_t *event, core_mqtt_event_t *core_event);

typedef struct {
    core_mqtt_process_handler_t handler;
    void *context;
} core_mqtt_process_data_t;

typedef struct {
    core_mqtt_process_data_t process_data;
    struct core_list_head linked_node;
} core_mqtt_process_data_node_t;

typedef struct {
    uint32_t interval_ms;
    uint8_t max_lost_times;
    uint32_t lost_times;
    uint64_t last_send_time;
} core_mqtt_heartbeat_t;

typedef struct {
    uint8_t enabled;
    uint32_t interval_ms;
    uint64_t last_retry_time;
    uint8_t backoff_enabled;         /*enabled backoff algorithm*/
    int32_t rand_ms;
    int32_t reconnect_counter;
} core_mqtt_reconnect_t;

typedef struct {
    /* network info */
    uint8_t network_type;       /* 0: TCP, 1: TLS */
    uint64_t connect_timestamp;
    uint32_t connect_time_used;
    uint64_t failed_timestamp;
    int32_t failed_error_code;

    /* heartbeat rtt info */
    uint64_t rtt;
} core_mqtt_nwkstats_info_t;

/* mqtt send/recv prepare handler, example(compressor、statistics) */
typedef struct {
    char *topic;
    uint16_t topic_len;
    uint8_t *payload;
    uint32_t payload_len;
} core_mqtt_msg_t;

#define STATE_COMPRESS_SUCCESS    1   /* prepare回调压缩模块，不需要压缩/解压缩 */

/**
 * @brief MQTTpub消息发送前预处理/pub接收后预处理的函数原型
 *
 * @param[in] context 回调函数的上下文
 * @param[in] src 预处理前的消息内容
 * @param[in] dest 预处理后的新消息内容
 * 
 * @return int32_t
 * @retval <STATE_SUCCESS 执行失败, 更多信息请参考@ref aiot_state_api.h
 * @retval =STATE_SUCCESS 执行回调成功，压缩模块中不需要压缩/解压缩
 * @retval =STATE_COMPRESS_SUCCESS 执行回调成功，压缩模块中完成了压缩/解压缩
 *  
 * @return void
 */
typedef int32_t (*core_mqtt_compress_handler_t)(void *context, const core_mqtt_msg_t *src, core_mqtt_msg_t *dest);

typedef struct {
    core_mqtt_compress_handler_t handler;
    void *context;
} core_mqtt_compress_data_t;

typedef struct {
    bo_sysdep_portfile_t *sysdep; // 系统依赖的端口文件
    void *network_handle; // 网络句柄
    char *host; // MQTT 服务器地址
    uint16_t port; // MQTT 服务器端口
    char *product_key; // 产品密钥
    char *device_name; // 设备名称
    char *device_secret; // 设备密钥
    char *username; // 用户名
    char *password; // 密码
    char *clientid; // 客户端 ID
    char *extend_clientid; // 扩展客户端 ID
    char *security_mode; // 安全模式
    uint16_t keep_alive_s; // 保活时间（秒）
    uint8_t clean_session; // 是否清除会话
    uint8_t append_requestid; // 是否附加请求 ID
    uint32_t connect_timeout_ms; // 连接超时时间（毫秒）
    core_mqtt_heartbeat_t heartbeat_params; // 心跳参数
    core_mqtt_reconnect_t reconnect_params; // 重连参数
    uint32_t send_timeout_ms; // 发送超时时间（毫秒）
    uint32_t recv_timeout_ms; // 接收超时时间（毫秒）
    uint32_t repub_timeout_ms; // 重发超时时间（毫秒）
    bo_sysdep_network_cred_t *cred; // 网络凭据
    uint8_t topic_header_check; // 主题头检查标志
    uint8_t has_connected; // 是否已连接
    uint8_t disconnected; // 是否断开连接
    uint8_t disconnect_api_called; // 是否调用了断开连接 API
    uint8_t exec_enabled; // 是否启用执行
    uint32_t exec_count; // 执行计数
    uint32_t deinit_timeout_ms; // 反初始化超时时间（毫秒）
    uint16_t packet_id; // 数据包 ID
    void *data_mutex; // 数据互斥锁
    void *send_mutex; // 发送互斥锁
    void *recv_mutex; // 接收互斥锁
    void *sub_mutex; // 订阅互斥锁
    void *pub_mutex; // 发布互斥锁
    void *process_handler_mutex; // 处理程序互斥锁
    struct core_list_head sub_list; // 订阅列表
    struct core_list_head pub_list; // 发布列表
    struct core_list_head process_data_list; // 处理数据列表
    aiot_mqtt_recv_handler_t recv_handler; // MQTT 接收消息处理函数
    aiot_mqtt_event_handler_t event_handler; // MQTT 事件处理函数
    core_mqtt_compress_data_t compress; // 压缩处理数据
    core_mqtt_compress_data_t decompress; // 解压缩处理数据
    core_mqtt_nwkstats_info_t nwkstats_info; // 网络统计信息

    void *userdata; // 用户数据
    uint16_t repub_list_limit; // 重发列表限制
} core_mqtt_handle_t;

/* default configuration */
#define CORE_MQTT_MODULE_NAME                      "MQTT"
#define CORE_MQTT_DEINIT_INTERVAL_MS               (100)

#define CORE_MQTT_DEFAULT_KEEPALIVE_S              (1200)
#define CORE_MQTT_DEFAULT_CLEAN_SESSION            (1)
#define CORE_MQTT_DEFAULT_CONNECT_TIMEOUT_MS       (10 * 1000)
#define CORE_MQTT_DEFAULT_HEARTBEAT_INTERVAL_MS    (25 * 1000)
#define CORE_MQTT_DEFAULT_REPUB_LIST_LIMIT         (50)
#define CORE_MQTT_DEFAULT_HEARTBEAT_MAX_LOST_TIMES (2)
#define CORE_MQTT_DEFAULT_SEND_TIMEOUT_MS          (5 * 1000)
#define CORE_MQTT_DEFAULT_RECV_TIMEOUT_MS          (5 * 1000)
#define CORE_MQTT_DEFAULT_REPUB_TIMEOUT_MS         (3 * 1000)
#define CORE_MQTT_DEFAULT_RECONN_ENABLED           (1)
#define CORE_MQTT_DEFAULT_RECONN_INTERVAL_MS       (2 * 1000)
#define CORE_MQTT_DEFAULT_RECONN_RANDLIMIT_MS      (1 * 1000)
#define CORE_MQTT_DEFAULT_RECONN_MAX_COUNTERS      (60)       /*mqtt 断线重连退避算法的最大计数*/
#define CORE_MQTT_DEFAULT_DEINIT_TIMEOUT_MS        (2 * 1000)

#define CORE_MQTT_DIAG_TLV_MQTT_CONNECTION         (0x0010)
#define CORE_MQTT_DIAG_TLV_MQTT_HEARTBEAT          (0x0020)

#define CORE_MQTT_NWKSTATS_RTT_THRESHOLD           (10000)

typedef enum {
    CORE_MQTTOPT_APPEND_PROCESS_HANDLER, // 添加处理程序,添加一个处理程序，用于处理 MQTT 事件。
    CORE_MQTTOPT_REMOVE_PROCESS_HANDLER, // 删除处理程序，移除一个处理程序，停止处理 MQTT 事件。
    CORE_MQTTOPT_COMPRESS_HANDLER, // 压缩处理程序，设置一个压缩处理程序，用于在发送 MQTT 消息前进行压缩。
    CORE_MQTTOPT_DECOMPRESS_HANDLER, // 解压缩处理程序，设置一个解压缩处理程序，用于在接收 MQTT 消息后进行解压缩。
    CORE_MQTTOPT_MAX // 选项最大值，枚举值的最大数量，用于边界检查。
} core_mqtt_option_t;

int32_t core_mqtt_setopt(void *handle, core_mqtt_option_t option, void *data);

char *core_mqtt_get_product_key(void *handle);

char *core_mqtt_get_device_name(void *handle);

uint16_t core_mqtt_get_port(void *handle);

int32_t core_mqtt_get_nwkstats(void *handle, core_mqtt_nwkstats_info_t *nwk_stats_info);

int32_t _core_mqtt_topic_compare(char *topic, uint32_t topic_len, char *cmp_topic, uint32_t cmp_topic_len);

#if defined(__cplusplus)
}
#endif

#endif

