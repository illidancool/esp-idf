/**
 * @file bo_dm_api.h
 * @brief 数据模型模块头文件, 提供了物模型数据格式的上云能力, 包括属性, 事件,
 * 服务和物模型二进制格式的数据上下行能力
 * @date 2020-01-20
 *
 * @copyright Copyright (C) 2023-2030
 *
 * @details
 *
 * 请按照以下流程使用API
 *
 * 1. 在使用物模型模块前, 用户应首先创建好一个MQTT实例
 *
 * 2. 调用`bo_dm_init`创建一个物模型实例, 保存实例句柄
 *
 * 3. 调用`bo_dm_setopt`配置`BO_DMOPT_MQTT_HANDLE`选项以设置MQTT句柄,
 * 此选项为强制配置选项
 *
 * 4.
 * 调用`bo_dm_setopt`配置`BO_DMOPT_RECV_HANDLER`和`BO_DMOPT_USERDATA`选项以注册数据接受回调函数和用户上下文数据指针
 *
 * 5. 在使用`bo_dm_send`发送消息前, 应先完成MQTT实例的建连
 *
 * 6. 调动`bo_dm_send`发送不同类型的消息到云平台,
 * 在注册的回调函数中处理各种类型的云平台下行消息
 *
 */

#ifndef __BO_DM_API_H__
#define __BO_DM_API_H__

#if defined(__cplusplus)
extern "C" {
#endif

#include <stdint.h>

/**
 * @brief -0x0A00~-0x0AFF表达SDK在data-model模块内的状态码
 */
#define STATE_DM_BASE (-0x0A00)

/**
 * @brief 用户发送@ref BO_DMMSG_EVENT_REPORT 消息时, 消息数据中的event_id为NULL
 */
#define STATE_DM_EVENT_ID_IS_NULL (-0x0A01)

/**
 * @brief 用户发送@ref BO_DMMSG_ASYNC_SERVICE_REPLY 或@ref
 * BO_DMMSG_SYNC_SERVICE_REPLY 消息时, 消息数据中的event_id为NULL
 */
#define STATE_DM_SERVICE_ID_IS_NULL (-0x0A02)

/**
 * @brief 用户发送@ref BO_DMMSG_SYNC_SERVICE_REPLY 消息时,
 * 消息数据中的rrpc_id为NULL
 */
#define STATE_DM_RRPC_ID_IS_NULL (-0x0A03)

/**
 * @brief 用户发送请求类消息时, 消息数据中的param为NULL
 */
#define STATE_DM_MSG_PARAMS_IS_NULL (-0X0A04)

/**
 * @brief 用户发送应答类消息时, 消息数据中的data为NULL
 */
#define STATE_DM_MSG_DATA_IS_NULL (-0X0A05)

/**
 * @brief 解析下行数据对应的topic时发生错误
 */
#define STATE_DM_INTERNAL_TOPIC_ERROR (-0x0A06)

/**
 * @brief 用户未调用@ref bo_dm_setopt 配置MQTT句柄
 */
#define STATE_DM_MQTT_HANDLE_IS_NULL (-0x0A07)

/**
 * @brief 接收到服务器下行消息时的日志状态码
 */
#define STATE_DM_LOG_RECV (-0x0A08)

/**
 * @brief 解析服务器下行消息失败时的日志状态码
 */
#define SATAE_DM_LOG_PARSE_RECV_MSG_FAILED (-0x0A09)



/* ------------1 j- 其他相关定义  开始------------------------- */
/**
 * @brief data-model模块的配置选项枚举类型定义. @ref bo_dm_setopt
 * 函数入数data的数据类型根据不同的选项而不同
 */
typedef enum {
    /**
     * @brief 模块依赖的MQTT句柄
     *
     * @details
     *
     * data-model模块依赖底层的MQTT模块, 用户必需配置正确的MQTT句柄,
     * 否则无法正常工作
     *
     * 数据类型: (void *)
     */
    BO_DMOPT_MQTT_HANDLE,

    /**
     * @brief 数据接收回调函数, data-model接收物联网平台的下行消息后调用此回调函数
     *
     * @details
     *
     * 数据类型: (bo_dm_recv_handler_t), 详细查看@ref bo_dm_recv_handler_t
     * 回调函数原型
     */
    BO_DMOPT_RECV_HANDLER,

    /**
     * @brief 指向用户上下文数据的指针
     *
     * @details
     *
     * 在用户注册的@ref bo_dm_recv_handler_t
     * 数据接收回调函数中会同过userdata参数将此指针返回给用户
     *
     * 数据类型: (void *)
     */
    BO_DMOPT_USERDATA,

    /**
     * @brief 用户是否希望接收post消息后的reply
     *
     * @details
     *
     * 是否要接收云端的reply消息. 1表示要接收, 0表示不要.
     *
     * 数据类型: (uint8_t) *)
     */
    BO_DMOPT_POST_REPLY,

    /**
     * @brief 配置选项数量最大值, 不可用作配置参数
     */
    BO_DMOPT_MAX,
} bo_dm_option_t;

/* ------------1 j- 其他相关定义  结束------------------------- */

/* ------------2 j- 发布主题 相关消息定义  开始------------------------- */
/* ------------2.1 j- 业务消息定义  开始------------------------- */
   /**
   * @brief j-data-model模块发送消息类型
   *
   * @details
   * 这个枚举类型包括了dm模块支持发送的所有数据类型,
   * 不同的消息类型将对于不同的消息结构体 用户可查看网页文档<a
   * href="https://help.aliyun.com/document_detail/89301.html">设备属性/事件/服务</a>进一步了解各种数据类型
   */
typedef enum {
    /**
     * @brief 属性上报, 消息结构体参考@ref bo_dm_msg_property_report_t \n
     * 成功发送此消息后, 将会收到@ref BO_DMRECV_PROPERTY_REPORT_REPLY 类型的应答消息
     */
    BO_DMMSG_PROPERTY_REPORT,//属性上报

    /**
     * @brief 属性设置应答, 消息结构体参考@ref bo_dm_msg_property_set_reply_t
     */
    BO_DMMSG_PROPERTY_SET_REPLY,  //属性设置响应

    /**
     * @brief 事件上报, 消息结构体参考@ref bo_dm_msg_event_post_t \n
     * 成功发送此消息后, 将会收到@ref BO_DMRECV_GENERIC_REPLY 类型的应答消息
     */
    BO_DMMSG_EVENT_REPORT,  //事件上报

    /**
     * @brief 异步服务应答, 消息结构体参考@ref bo_dm_msg_async_service_reply_t
     */
    BO_DMMSG_ASYNC_SERVICE_INVOKE_REPLY,  //服务调用响应

    /**
     * @brief 同步服务应答, 消息结构体参考@ref bo_dm_msg_sync_service_reply_t
     */
    BO_DMMSG_OTA_INFORM,  //OTA升级

    /**
     * @brief 消息数量最大值, 不可用作消息类型
     */
    BO_DMMSG_MAX, //消息类型最大值
} bo_dm_msg_type_t;

/*
 * {
"id": "123",
"version": "1.0",
"sys":{
    "ack":0
},
"params": {
    "Power": {
        "value": "on",
        "time": 1524448722000
    },
    "WF": {
        "value": 23.6,
        "time": 1524448722000
    }
},
"method": "thing.event.property.post"
}


 */
/**
 * @brief <b>物模型属性上报</b>消息结构体
 */
typedef struct {
    /**
     * @brief 字符串形式的JSON结构体, <b>必须以结束符'\0'结尾</b>.
     * 包含用户要上报的属性数据, 如<i>"{\"LightSwitch\":0}"</i>
     */
    char *data;
} bo_dm_msg_property_report_t;

/**
 * @brief <b>属性设置应答</b>消息结构体, 用户在收到@ref BO_DMRECV_PROPERTY_SET 类型的属性设置后, 可发送此消息进行回复
 */
typedef struct {
    /**
       * @brief 消息标识符, uint64_t类型的整数, <b>必须与属性设置的消息标示符一致</b>
     */
    uint64_t msg_id;
    /**
 * @brief 毫秒级时间戳, uint64_t类型的整数
 */
    uint64_t timestamp_ms;
    /**
       * @brief 设备端状态码, 200-请求成功, 更多状态码查看<a href="https://help.aliyun.com/document_detail/89309.html">设备端通用code</a>
     */
    uint32_t code;
    /**
       * @brief 设备端应答数据, 字符串形式的JSON结构体, <b>必须以结束符'\0'结尾</b>, 如<i>"{}"</i>表示应答数据为空
     */
    char *data;
} bo_dm_msg_property_set_reply_t;

/**
 * @brief <b>物模型事件上报</b>消息结构体
 */
typedef struct {
    /**
       * @brief 消息标识符, uint64_t类型的整数, <b>必须与属性设置的消息标示符一致</b>
     */
    uint64_t msg_id;

    /**
       * @brief 事件标示符, <b>必须为以结束符'\0'结尾的字符串</b>
     */
    char *event_id;

    /**
       * @brief 字符串形式的JSON结构体, <b>必须以结束符'\0'结尾</b>. 包含用户要上报的事件数据, 如<i>"{\"ErrorNum\":0}"</i>
     */
    char *data;
} bo_dm_msg_event_report_t;

/*
 * {
    "id": "123",
    "version": "1.0",
    "params": {
        "Power": "on",
        "WF": "2"
    },
    "method": "thing.service.${tsl.service.identifier}"
}
 * */
/**
 * @brief <b>异步服务调用应答</b>消息结构体，用户在收到@ref BO_DMRECV_ASYNC_SERVICE_INVOKE 类型的异步服务调用消息后, 应发送此消息进行应答
 */
typedef struct {
    /**
     * @brief 消息标识符, uint64_t类型的整数, 与异步服务调用的消息标示符一致
     */
    uint64_t msg_id;
    /**
     * @brief 服务标识符, 与异步服务调用的服务标示符一致
     */
    char *service_id;
    /**
     * @brief 设备端状态码, 200-请求成功, 更多状态码查看<a
     * href="https://help.aliyun.com/document_detail/89309.html">设备端通用code</a>
     */
    uint32_t code;
    /**
     * @brief 设备端应答数据, 字符串形式的JSON结构体, 必须以结束符'\0'结尾, 如"{}"表示应答数据为空
     */
    char *data;
} bo_dm_msg_async_service_invoke_reply_t;

/**
 * 还未实现，后续再补充：需要实现两个命令字  5.13.1 升级启动（升级包大小通知）0x0A  和5.13.2 升级包传输 0x0B
 * @brief <b>OTA升级应答</b>消息结构体，用户再收到@ref BO_DMRECV_OTA_UPGRADE 类型的OTA升级消息后，应发送此消息进行应答
 */
typedef struct {
    /**
     * @brief OTA升级通知消息的版本号
     */
    char *version;
    /**
     * @brief OTA升级通知消息的URL
     */
    char *url;
    /**
     * @brief OTA升级通知消息的文件大小
     */
    uint32_t file_size;
    /**
     * @brief OTA升级通知消息的文件校验码
     */
    char *file_md5;
} bo_dm_msg_ota_inform_t;

/**
 * @brief data-model模块发送消息的消息结构体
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
    /**
     * @brief 消息类型, 可参考@ref bo_dm_msg_type_t
     */
    bo_dm_msg_type_t type;
    /**
     * @brief 消息数据联合体, 不同的消息类型将使用不同的消息结构体
     */
    union {
        bo_dm_msg_property_report_t property_report;
        bo_dm_msg_property_set_reply_t property_set_reply;
        bo_dm_msg_event_report_t event_report;
        bo_dm_msg_async_service_invoke_reply_t async_service_invoke_reply;
        bo_dm_msg_ota_inform_t ota_inform;
    } data;
} bo_dm_msg_t;
/* ------------2.1 j- 业务消息定义 结束------------------------- */

/* ------------2 j- 发布主题 相关消息定义  结束-------------------------- */

/* ------------3 j- 订阅主题 接收相关的消息定义  开始------------------------- */
/* ------------3.1 j- 业务消息定义 开始------------------------- */
/**
 * @brief data-model模块接受消息类型枚举
 *
 * @details
 *
 * 这个枚举类型包括了dm模块支持接收的所有数据类型,
 * 不同的消息类型将对于不同的消息结构体 用户可查看网页文档<a
 * href="https://help.aliyun.com/document_detail/89301.html">设备属性/事件/服务</a>进一步了解各种数据类型
 *
 */
typedef enum {
    /**
     * @brief 上报属性后服务器返回的应答消息, 消息数据结构体参考@ref
     * bo_dm_recv_property_report_reply_t
     */
    BO_DMRECV_PROPERTY_REPORT_REPLY,

    /**
     * @brief 服务器下发的属性设置消息, 消息数据结构体参考@ref
     * bo_dm_recv_property_set_t,
     */
    BO_DMRECV_PROPERTY_SET,

    /**
     * @brief 上报事件后服务器返回的应答消息, 消息数据结构体参考@ref
     * bo _dm_recv_event_report_reply_t
     */
    BO_DMRECV_EVENT_REPORT_REPLY,

    /**
     * @brief 服务器下发的异步服务调用消息, 消息数据结构体参考@ref
     * bo_dm_recv_async_service_invoke_t
     */
    BO_DMRECV_ASYNC_SERVICE_INVOKE,
    /**
     * @brief 服务器下发的OTA消息, 消息数据结构体参考@ref
     * bo_dm_recv_ota_upgrade_t
     */
    BO_DMRECV_OTA_UPGRADE,

    /**
     * @brief 消息数量最大值, 不可用作消息类型
     */
    BO_DMRECV_MAX,
} bo_dm_recv_type_t;

/*
 * {
"code": 200,
"data": {},
"id": "123",
"message": "success",
"method": "thing.event.property.post",
"version": "1.0"
}
 * */

/**
 * @brief <b>属性上报云端应答/b>消息结构体@ref BO_DMRECV_PROPERTY_REPORT_REPLY
 */
typedef struct {
    /**
     * @brief 消息标识符, uint64_t类型的整数, 与属性上报或事件上报的消息标示符一致
     */
    uint64_t msg_id;
    /**
   * @brief 毫秒级时间戳, uint64_t类型的整数
   */
    uint64_t timestamp_ms;
    /**
     * @brief 设备端错误码, 200-请求成功, 更多错误码码查看<a
     * href="https://help.aliyun.com/document_detail/120329.html">设备端错误码</a>
     */
    uint32_t code;
} bo_dm_recv_property_report_reply_t;

/*
 * {
  "msgId": "xxxx-xxxx-xxxx",
  "time": "1718264359000",
  "data": {
    "code1": 111,
    "code2": "xxxx"
  }
}
 code1 为dpid1，111为dpid1的值
 需要增加dpid映射表，包含数据类型等信息
 云端下发时基于dpid映射表选择发送到哪个主题上
 */
// 定义sys子结构体
typedef struct {
    /**
     * @brief 是否需要应答, 0-不需要应答, 1-需要应答
     */
    uint8_t ack;
} sys_t;

/**
 * @brief <b>属性设置</b>消息结构体@ref BO_DMRECV_PROPERTY_SET
 */
typedef struct {
    /**
       * @brief 消息标识符, uint64_t类型的整数
     */
    uint64_t msg_id;
    /**
 * @brief 毫秒级时间戳, uint64_t类型的整数
 */
    uint64_t timestamp_ms;
    /**
     * @brief 系统信息, 包含ack字段, 0-不需要应答, 1-需要应答
     */
    sys_t sys;
    /**
       * @brief 服务器下发的属性数据, 为字符串形式的JSON结构体, 此字符串<b>不</b>以结束符'\0'结尾, 如<i>"{\"LightSwitch\":0}"</i>
     */
    char *data;
    /**
       * @brief 属性数据的字符串长度
     */
    uint32_t data_len;

} bo_dm_recv_property_set_t;

/**
 * @brief <b>事件上报云端应答</b>消息结构体@ref BO_DMRECV_EVENT_REPORT_REPLY
 */
typedef struct {
    /**
     * @brief 消息标识符, uint64_t类型的整数, 与属性上报或事件上报的消息标示符一致
     */
    uint64_t msg_id;
    /**
* @brief 毫秒级时间戳, uint64_t类型的整数
*/
    uint64_t timestamp_ms;
    /**
     * @brief 设备端错误码, 200-请求成功, 更多错误码码查看<a
     * href="https://help.aliyun.com/document_detail/120329.html">设备端错误码</a>
     */
    uint32_t code;
} bo_dm_recv_event_report_reply_t;

/**
 * @brief <b>异步服务调用</b>消息结构体 @ref BO_DMRECV_ASYNC_SERVICE_INVOKE
 */
typedef struct {
    /**
     * @brief 消息标识符, uint64_t类型的整数
     */
    uint64_t msg_id;
    /**
* @brief 毫秒级时间戳, uint64_t类型的整数
*/
    uint64_t timestamp_ms;
    /**
 * @brief 系统信息, 包含ack字段, 0-不需要应答, 1-需要应答
 */
    sys_t sys;
    /**
     * @brief 服务调用的输入参数数据, 为字符串形式的JSON结构体, 此字符串<b>不</b>以结束符'\0'结尾, 如<i>"{\"LightSwitch\":0}"</i>
     */
    char *data;
    /**
     * @brief 输入参数的字符串长度
     */
    uint32_t data_len;
} bo_dm_recv_async_service_invoke_t;

/**
 * @brief <b>OTA升级</b>消息结构体 @ref BO_DMRECV_OTA_UPGRADE
 */
typedef struct {
    /**
       * @brief 消息标识符, uint64_t类型的整数
     */
    uint64_t msg_id;
    /**
       * @brief 服务器下发的属性数据, 为字符串形式的JSON结构体, 此字符串<b>不</b>以结束符'\0'结尾, 如<i>"{\"LightSwitch\":0}"</i>
     */
    char *params;
    /**
       * @brief 属性数据的字符串长度
     */
    uint32_t params_len;
} bo_dm_recv_ota_upgrade_t;

/**
 * @brief data-model模块接收消息的结构体
 */
typedef struct {
    /**
     * @brief 消息所属设备的product_key, 不配置则默认使用MQTT模块配置的product_key
     */
    char *product_key;
    /**
     * @brief 消息所属设备的device_name, 不配置则默认使用MQTT模块配置的device_name
     */
    char *device_name;
    /**
     * @brief 接收消息的类型, 可参考@ref bo_dm_recv_type_t
     */
    bo_dm_recv_type_t type;
    /**
     * @brief 消息数据联合体, 不同的消息类型将使用不同的消息结构体
     */
    union {
        bo_dm_recv_property_report_reply_t property_report_reply;
        bo_dm_recv_property_set_t property_set;
        bo_dm_recv_event_report_reply_t event_report_reply;
        bo_dm_recv_async_service_invoke_t async_service_invoke;
        bo_dm_recv_ota_upgrade_t ota_upgrade;
    } data;
} bo_dm_recv_t;

/* ------------3.1 j- 业务消息定义 结束------------------------- */
/* ------------3 j- 订阅主题 接收相关的消息定义  结束------------------------------------------ */





/**
 * @brief data-model模块消息接收回调函数的函数原型定义,
 * 当模块接收到服务器下行数据后将调用此回调函数,
 * 并将消息数据通过<i>recv</i>参数输入给用户, \n
 * 同时将用户上下文数据指针通过<i>userdata</i>参数返回给用户
 *
 * @param[in] handle data-model实例句柄
 * @param[in] recv   服务下发的消息数据,
 * <b>消息结构体中的所有数据指针在离开回调函数后将失效,
 * 保存消息数据必须使用内存复制的方式</b>
 * @param[in] userdata 指向用户上下文数据的指针, 这个指针由用户通过调用@ref
 * bo_dm_setopt 配置@ref BO_DMOPT_USERDATA 选项设置
 *
 * @return void
 */
typedef void (*bo_dm_recv_handler_t)(void *handle, const bo_dm_recv_t *recv,
                                     void *userdata);

/* ------------ 以下为函数定义 ------------------------------------------ */
/**
 * @brief 初始化data-model实例
 * @return void*
 * @retval 非NULL data-model实例句柄
 * @retval NULL 初始化失败, 一般是内存分配失败导致
 */
void *bo_dm_init(void);

/**
 * @brief 设置data-model参数
 *
 * @param[in] handle data-model实例句柄
 * @param[in] option 配置选项, 更多信息请查看@ref bo_dm_option_t
 * @param[in] data   配置数据, 更多信息请查看@ref bo_dm_option_t
 *
 * @return int32_t
 * @retval STATE_SUCCESS 参数配置成功
 * @retval STATE_USER_INPUT_NULL_POINTER 入参handle或data为NULL
 * @retval STATE_USER_INPUT_OUT_RANGE 入参optioin的枚举值>=BO_DMOPT_MAX
 * @retval others 参考@ref aiot_state_api.h
 *
 */
int32_t bo_dm_setopt(void *handle, bo_dm_option_t option, void *data);

/*
 * bo_sub_topic_mapping(...)函数的作用是订阅数据模型相关的主题。它遍历 g_dm_recv_topic_mapping 数组中的每个主题，使用product_key和device_name
 * 替换模板中的 `+`，然后订阅主题。
 * */
int32_t bo_sub_topic_mapping(void *mqtt_handle, void *dm_handle, const char *product_key, const char
*device_name);

/**
 * @brief  向云端发送业务消息
 * @protectedsection 发送一条业务消息（data-model消息）到云端, 消息类型和消息数据由msg入参决定
 * @param[in] handle data-model实例句柄
 * @param[in] msg    消息结构体, 可指定发送消息的设备<i>productKey</i>,
 * @param[in] msgid 消息标识符

 * @return int32_t
 * @retval >=STATE_SUCCESS 消息发送成功, 对于@ref BO_DMMSG_PROPERTY_REPORT, @ref
 * BO_DMMSG_EVENT_REPORT, @ref BO_DMMSG_PROPERTY_SET_REPLY 和@ref
 * BO_DMMSG_ASYNC_SERVICE_INVOKE_REPLY 消息, \n
 * 发送成功返回值为>STATE_SUCCESS的消息标示符<i>msg_id</i>值
 * @retval STATE_USER_INPUT_NULL_POINTER 入参<i>handle</i>或<i>msg</i>为NULL
 * @retval STATE_USER_INPUT_OUT_RANGE 入参<i>msg</i>的结构体成员<i>type</i> >=
 * BO_DMMSG_MAX
 * @retval STATE_SYS_DEPEND_MALLOC_FAILED 内存分配失败
 * @retval STATE_DM_MQTT_HANDLE_IS_NULL 用户未调用@ref bo_dm_setopt
 * 配置MQTT句柄
 * @retval others 参考@ref bo_state_api.h 或@ref STATE_DM_BASE
 * 中对应的错误码说明
 *
 */
int32_t bo_dm_send(void *handle, const bo_dm_msg_t *msg, uint64_t *msgid);
//根据不同的消息类型，调用该类型消息对应的发送函数，对应关系如下
//属性上报：内部函数_dm_send_property_report  对应 msg.type = BO_DMMSG_PROPERTY_REPORT; （函数名称前带有 “_” 表示内部私有）
//属性设置：


/**
 * @brief 销毁data-model实例, 释放资源
 * @param[in] p_handle 指向data-model实例句柄的指针
 * @return int32_t
 * @retval STATE_SUCCESS 执行成功
 * @retval <STATE_SUCCESS 执行失败
 *
 */
int32_t bo_dm_deinit(void **p_handle);

#if defined(__cplusplus)
}
#endif

#endif /* #ifndef __BO_DM_API_H__ */
