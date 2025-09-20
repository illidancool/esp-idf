/**********************************Copyright (c)**********************************
**                       版权所有 (C), 2015-2020, intelligent iot
**
**                             intelligent iot
**
*********************************************************************************/
/**
 * @file    system.c
 * @author  intelligent iot
 * @version v1.0.0
 * @date    2024.7.23
 * @brief   串口数据处理，用户无需关心该文件实现内容
 */


#define SYSTEM_GLOBAL

//#include "../../components/iot_core_sdk/include/wifi.h"
#include "wifi.h"
#include "esp_blufi.h"

/*j- 添加 开始*/
#include "aiot_mqtt_api.h"
#include "aiot_state_api.h"
#include "core_mqtt.h"
#include "core_sdk.h"
#include "dm_private.h"
#include "esp_log.h"
#include "nvs.h"

#include "esp_app_desc.h"

//static const char *TAG_UART = "UART_EXAMPLE";


/**
 * @brief  写mod_uart字节 原名：写wifi_uart字节 set_wifi_uart_byte
 * @param[in] {dest} 缓存区其实地址
 * @param[in] {byte} 写入字节值
 * @return 写入完成后的总长度
 */
unsigned short set_mod_uart_byte(unsigned short dest, unsigned char byte) {
    unsigned char *obj = (unsigned char *) mod_uart_tx_buf + DATA_START + dest;

    *obj = byte;
    dest += 1;
    LOGD_DEBUG(TAG_UART, "set_mod_uart_byte dest=%d", dest); // #j调试代码：打印 dest 的值
    return dest;
}

/**
 * @brief  写mod_uart_buffer 原名： 写wifi_uart_buffer， set_wifi_uart_buffer
 * @param[in] {dest} 目标地址
 * @param[in] {src} 源地址
 * @param[in] {len} 数据长度
 * @return 写入结束的缓存地址
 */
unsigned short set_mod_uart_buffer(unsigned short dest, const unsigned char *src, unsigned short len) {
    unsigned char *obj = (unsigned char *) mod_uart_tx_buf + DATA_START + dest;

    my_memcpy(obj, src, len);

    dest += len;
    return dest;
}

/**
 * @brief  计算校验和
 * @param[in] {pack} 数据源指针
 * @param[in] {pack_len} 计算校验和长度
 * @return 校验和
 */
unsigned char get_check_sum(unsigned char *pack, unsigned short pack_len) {
    unsigned short i;
    unsigned char check_sum = 0;

    for (i = 0; i < pack_len; i++) {
        check_sum += *pack++;
    }

    return check_sum;
}

/**
 * @brief  串口发送一段数据
 * @param[in] {in} 发送缓存指针
 * @param[in] {len} 数据发送长度
 * @return Null
 */
static void wifi_uart_write_data(unsigned char *in, unsigned short len) {
    if ((NULL == in) || (0 == len)) {
        return;
    }

    while (len--) {
        uart_transmit_output(*in);
        in++;
    }
}

/**
 * @brief  模组向设备mcu串口发送一帧数据
 * @param[in] {fr_type} 帧类型
 * @param[in] {fr_ver} 帧版本
 * @param[in] {len} 数据长度
 * @return Null
 */
void mod_uart_write_frame(unsigned char fr_type, unsigned char fr_ver, unsigned short len) {
    LOGD_DEBUG(TAG_UART, "mod_uart_write_frame send to mcu, fr_type=%d, fr_ver=%d, len=%d", fr_type,
               fr_ver, len); //#j调试代码
    unsigned char check_sum = 0;

    mod_uart_tx_buf[HEAD_FIRST] = 0x55;
    mod_uart_tx_buf[HEAD_SECOND] = 0xaa;
    mod_uart_tx_buf[PROTOCOL_VERSION] = fr_ver;
    mod_uart_tx_buf[FRAME_TYPE] = fr_type;
    mod_uart_tx_buf[LENGTH_HIGH] = len >> 8;
    mod_uart_tx_buf[LENGTH_LOW] = len & 0xff;

    len += PROTOCOL_HEAD;
    check_sum = get_check_sum((unsigned char *) mod_uart_tx_buf, len - 1);
    mod_uart_tx_buf[len - 1] = check_sum;

/*
      { //#j 打印 mod_uart_tx_buf 缓存数据
        unsigned short i;
        LOGD_DEBUG(TAG_UART, "mod_uart_tx_buf length=%d", len); //#j调试代码
        // 打印 mod_uart_tx_buf 缓存数据的函数
        LOGD_DEBUG(TAG_UART, "mod_uart_tx_buf data:"); //#j调试代码
        for (i = 0; i < len; i++) {
            LOGD_DEBUG(TAG_UART, "%02X ", mod_uart_tx_buf[i]); //以十六进制格式打印每个字节
            if ((i + 1) % 16 == 0) { // 每16个字节换一行，以便于阅读
                LOGD_DEBUG(TAG_UART, "\n"); //#j调试代码
            }
        }
        LOGD_DEBUG(TAG_UART, "\n"); //#j调试代码
    }
    */

    wifi_uart_write_data((unsigned char *) mod_uart_tx_buf, len);
}

/**
 * @brief  持久化保存从mcu查询到设定的wifi模组工作模式
 * @param  wifi_work_mode wifi模组工作模式
 * @return Null
 */
static void set_mod_wifi_mode(unsigned short wifi_work_mode) {
    nvs_handle_t nvs_handle;
    esp_err_t ret;

    // 打开 NVS 分区
    ret = nvs_open("storage", NVS_READWRITE, &nvs_handle);
    if (ret != ESP_OK) {
        ESP_LOGE("NVS", "Error (%s) opening NVS handle!", esp_err_to_name(ret));
    }
    // 读取ifi·模组工作模式 缓存到 flash_wifi_work_mode 变量中
    uint16_t flash_wifi_work_mode;
    LOGD_DEBUG(TAG_UART, "wifi_work_mode=%u", wifi_work_mode); //#j调试代码
    ret = nvs_get_u16(nvs_handle, "wifi_work_mode", &flash_wifi_work_mode);
    LOGD_DEBUG(TAG_UART, "flash_wifi_work_mode=%u", flash_wifi_work_mode); //#j调试代码
    if ((ret == ESP_ERR_NVS_NOT_FOUND) || (flash_wifi_work_mode != wifi_work_mode)) {
        // 如果不存在或者和接收到的数据不相同，则创建或改写数据，覆盖和改写数据都是使用 nvs_set_u16函数
        ret = nvs_set_u16(nvs_handle, "wifi_work_mode", wifi_work_mode);
        if (ret != ESP_OK) {
            ESP_LOGE("NVS", "Error (%s) setting wifi_work_mode!", esp_err_to_name(ret));
        }
        ret = nvs_commit(nvs_handle);
        if (ret != ESP_OK) {
            ESP_LOGE("NVS", "Error (%s) committing wifi_work_mode!", esp_err_to_name(ret));
        }
    } else if (ret == ESP_OK) {
        // 如果存在，则打印日志
        ESP_LOGI("NVS", "wifi_work_mode already exists, value=%u", flash_wifi_work_mode);

    } else {
        ESP_LOGE("NVS", "Error (%s) reading wifi_work_mode!", esp_err_to_name(ret));
    }
    // 关闭 NVS 分区
    nvs_close(nvs_handle);
}

/**
 * @brief  获取dpid在  数据点映射表 中的序号
 * @param[in] {dpid} dpid
 * @return dp序号
 */
static unsigned char get_g_dp_mapping_dpid_index(unsigned char dpid) {
    LOGD_DEBUG(TAG_UART, "get_g_dp_mapping_dpid_index dpid=%d", dpid); //#j调试代码
    unsigned char index;
    unsigned char total = get_g_dp_mapping_total();

    for (index = 0; index < total; index++) {
        if (g_dp_mapping[index].dpid == dpid) {
            break;
        }
    }
    return index;
}
//#j 添加函数代码
/**
 * @brief 根据dp_id查找对应的功能类型
 * @param[in] {dpid} dpid
 * @return dp序号
 */
//static unsigned char get_dp_func_type_index(unsigned char dpid) {
//    unsigned char index;
//    unsigned char total =get_dp_func_type_total();
//
//    for (index = 0; index <total; index++) {
//        if (dp_func_type_mapping[index].dp_id == dpid) {
//            break;
//        }
//    }
//    return index;
//}

/**
 * @brief  心跳包检测 模组端
 * @param  Null
 * @return Null
 */
static void mod_heat_beat_check(void) {
    //TODO: 判断MCU返回的心跳响应数据为第一次时，发送设备联网状态给MCU
    EventBits_t bits = xEventGroupGetBits(s_func_evt_grp);
//    ESP_LOGI(TAG_UART, "mod_heat_beat_check"); //#j调试代码
    if (!(bits & HEART_BIT)) {
        xEventGroupSetBits(s_func_evt_grp, HEART_BIT); // 设置事件组位
    }
}

/**
 * @brief      查询产品信息：发送”查询产品信息“协议数据帧给设备MCU，获取产品信息
 * @param       无
 * @retval      无
 */
void product_info_query_download(void) {
    unsigned char length = 0;
    //    length = set_mod_uart_byte(length, TRUE);
    // 55 AA 00 01 00 00 00
    mod_uart_write_frame(PRODUCT_INFO_CMD, MCU_TX_VER, length);
}

/**
 * @brief  产品信息上传
 * @param  Null
 * @return Null
 */
static void mod_product_info_send(void *handle) {
    int32_t res = STATE_SUCCESS;
    dm_handle_t *dm_handle = (dm_handle_t *) handle;
    core_mqtt_handle_t *mqtt_handle = dm_handle->mqtt_handle;

    const esp_app_desc_t *app_desc = esp_app_get_description();     // 获取固件版本号

    char pub_topic[128]; // 属性上报主题，调整大小以适应拼接后的字符串
    snprintf(pub_topic, sizeof(pub_topic), "/%s/%s/user/thing/property/report", product_key, device_name);//属性上报主题
    char pub_payload[256]; // 分配足够的内存空间
    snprintf(pub_payload, sizeof(pub_payload), "{\"p\":\"%s\",\"v\":\"%s\",\"m\":2}", product_key, app_desc->version);
//    snprintf(pub_payload, sizeof(pub_payload), "{\"p\":\"%s\",\"v\":\"%s\",\"m\":2}", product_key, FIRMWARE_VERSION);

//传入offset ，获取数据长度
//基于获取的数据长度，将数据存储到临时缓冲区
//将HEX数据转化成json格式
//获取该json数据的所有键值对
//
//    unsigned short total_len = (mod_data_process_buf[offset + LENGTH_HIGH] << 8) | mod_data_process_buf[offset + LENGTH_LOW];
    res = aiot_mqtt_pub(mqtt_handle, pub_topic, (uint8_t *) pub_payload, (uint32_t) strlen(pub_payload), 0);   //#j调试代码
    if (res < 0) {
        LOGE_DEBUG(TAG_UART, "aiot_mqtt_property_sub failed, res = -0x%lX", -res); //错误日志：提示
    }

}

/**
 * @brief  设定模组工作方式
 * @param[in] {offset} 数据起始位
 * @param[in] {total_len} 数据长度
 * @return Null
 */
static void mod_work_mode_set(unsigned short offset) {
    unsigned short wifi_work_mode; //wifi模组工作模式，jy添加
    unsigned short total_len =
            (mod_data_process_buf[offset + LENGTH_HIGH] << 8) | mod_data_process_buf[offset + LENGTH_LOW];

    if (total_len == 0) // total_len：数据长度； 数据长度=0 表示模组工作模式为“MCU 与模组配合处理 ” 存储在NVS的数据使用0，数据长度=2 表示模组工作模式为
        // “模组自处理模式”，存储在NVS的数据为 帧数据的“数据”字段（首字节为Wi-Fi 状态指示GPIO序号。次字节为Wi-Fi 重置按键GPIO 序号）
    {
        set_mod_wifi_mode(0);//设置模组工作模式为MCU 与模组配合处理 模式  mcu_wifi_mode取值为0
    } else {
        wifi_work_mode = (mod_data_process_buf[offset + DATA_START] << 8) |
                         mod_data_process_buf[offset + DATA_START + 1];
        LOGD_DEBUG(TAG_UART, "wifi_work_mode=%d", wifi_work_mode); //#j调试代码
        set_mod_wifi_mode(wifi_work_mode);//设置模组作模式为模组自处理模式  mcu_wifi_mode取值为 ：首字节为Wi-Fi 状态指示GPIO
        // 序号。次字节为Wi-Fi 重置按键GPIO 序号
    }
}

/**
 * @brief  重置wifi处理
 * @param Null
 * @return Null
 */
static void mod_wifi_reset_handle(void) {
    xEventGroupSetBits(s_func_evt_grp, BLUFI_START_BIT);
    g_blufi_states = TRUE; //蓝牙配网状态 ，false: blufi已关闭 true:blufi配网进行中

    if (ESP_OK == send_net_status_to_queue(WIFI_FAST_PROVISIONING)) //发送网络状态触发的队列消息
    {
        mod_uart_write_frame(WIFI_RESET_CMD, MCU_TX_VER, 0); //发送重置wifi成功，模组进入BLUFI配网状态
    } else {
        ESP_LOGE(TAG_UART, "send_net_status_to_queue failed"); //错误日志：提示
    }
}

/**
 * @brief  上报数据处理
 * @details 处理来自设备mcu的dp数据
 * @param[in] {value} 上报数据源指针
 * @param[in] {handle} dm模块句柄
 * @return 返回数据处理结果
 */
static unsigned char mod_data_point_handle(const unsigned char value[], void *handle) {
    unsigned char dp_id, index;
    unsigned char dp_type;
    unsigned char ret = 0;
    unsigned short dp_len;

    dp_id = value[0];
    dp_type = value[1];
    dp_len = value[2] * 0x100;
    dp_len += value[3];

    index = get_g_dp_mapping_dpid_index(dp_id); //获取dpid在序号类型映射表中的序号

    if (dp_type != g_dp_mapping[index].type) {//验证接收到的"hex数据"中的dp_type是否与预先定义g_dp_mapping中的匹配
        //错误提示
        LOGE_DEBUG(TAG_UART, "dp_type error !!!"); //错误日志：提示
        return ret;
    } else {
        ret = dp_send_common_handle(dp_id, value + 4, dp_len, handle); //为当前函数提供的参数包括：dpid、dp数据缓冲区地址、dp数据长度
//        ret = dp_send_handle(dp_id, value + 4, dp_len, handle); //为当前函数提供的参数包括：dpid、dp数据缓冲区地址、dp数据长度
    }
    return ret;
}


#ifdef WEATHER_ENABLE
/**
 * @brief  天气数据解析
 * @param[in] {p_data} 接收数据指针
 * @param[in] {data_len} 接收数据长度
 * @return Null
 */
static void weather_data_raw_handle(const unsigned char p_data[], unsigned short data_len)
{
    int i = 1;
    int can_len = 0;
    char can[15] = {0};
    char day = 0;
    int type1 = 0;
    unsigned char value_string[100] = {0};
    int val_cnt = 0;
    int val_len = 0;

    if(p_data[0] != 1 || data_len < 1) {
        //接收失败
    }else {
        if(data_len < 4) {
            //数据为空
        }

        while (i < data_len) {
            can_len = p_data[i];

            my_memset(can, '\0', 15);
            my_memcpy(can, p_data + i + 1, can_len - 2);

            day = p_data[i + can_len] - '0';

            type1 = p_data[i + 1 + can_len];
            if(type1 != 0 && type1 != 1) {
                return;
            }

            my_memset(value_string, '\0', 100);
            val_cnt = i + 1 + can_len + 1;
            val_len = p_data[val_cnt];
            if (type1 == 0) { //int32
                weather_data_user_handle(can+2, type1, p_data+val_cnt+1, day);
            }
            else if(type1 == 1) { //string
                my_memcpy(value_string, p_data + val_cnt + 1, val_len);
                weather_data_user_handle(can+2, type1, value_string, day);
            }

            i += 1 + can_len + 1 + 1 + val_len;
        }

        mod_uart_write_frame(WEATHER_DATA_CMD, 0, 0);
    }
}
#endif

#ifdef WIFI_STREAM_ENABLE
/**
 * @brief  流数据传输
 * @param[in] {id} 流服务标识
 * @param[in] {offset} 偏移量
 * @param[in] {buffer} 数据地址
 * @param[in] {buf_len} 数据长度
 * @return Null
 * @note   Null
 */
unsigned char stream_trans(unsigned short id, unsigned int offset, unsigned char *buffer, unsigned short buf_len)
{
    unsigned short send_len = 0;

    stream_status = 0xff;

    if(stop_update_flag == ENABLE)
        return ERROR;

    //ID
    send_len = set_wifi_uart_byte(send_len,id / 0x100);
    send_len = set_wifi_uart_byte(send_len,id % 0x100);
    //Offset
    send_len = set_wifi_uart_byte(send_len,offset >> 24);
    send_len = set_wifi_uart_byte(send_len,offset >> 16);
    send_len = set_wifi_uart_byte(send_len,offset >> 8);
    send_len = set_wifi_uart_byte(send_len,offset % 256);
    //data
    send_len = set_mcu_uart_buffer(send_len, buffer, buf_len);
    mcu_uart_write_frame(STREAM_TRANS_CMD, MCU_TX_VER, send_len);
    return SUCCESS;
}

/**
 * @brief  多地图流数据传输
 * @param[in] {pro_ver} 地图服务协议版本
 * @param[in] {id} 地图流服务会话ID
 * @param[in] {sub_id} 子地图ID
 * @param[in] {sub_id_pro_mode} 子地图ID数据处理方式
 * @ref           0x00:继续累加
 * @ref           0x00:清除上传的数据
 * @param[in] {offset} 偏移量
 * @param[in] {buffer} 数据地址
 * @param[in] {buf_len} 数据长度
 * @return Null
 * @note   Null
 */
unsigned char maps_stream_trans(unsigned char pro_ver, unsigned short id, unsigned char sub_id, unsigned char sub_id_pro_mode,
                                unsigned int offset, unsigned char *buffer, unsigned short buf_len)
{
    unsigned short send_len = 0;

    maps_stream_status = 0xff;

    if(stop_update_flag == ENABLE)
        return ERROR;

    //地图服务协议版本
    send_len = set_wifi_uart_byte(send_len, pro_ver);

    //地图流服务会话ID
    send_len = set_wifi_uart_byte(send_len,id / 0x100);
    send_len = set_wifi_uart_byte(send_len,id % 0x100);

    //子地图ID
    send_len = set_wifi_uart_byte(send_len, sub_id);

    //子地图ID数据处理方式
    send_len = set_wifi_uart_byte(send_len, sub_id_pro_mode);

    //偏移量
    send_len = set_wifi_uart_byte(send_len,offset >> 24);
    send_len = set_wifi_uart_byte(send_len,offset >> 16);
    send_len = set_wifi_uart_byte(send_len,offset >> 8);
    send_len = set_wifi_uart_byte(send_len,offset % 256);
    //Data
    send_len = set_mcu_uart_buffer(send_len, buffer, buf_len);
   mod_uart_write_frame(MAPS_STREAM_TRANS_CMD, MCU_TX_VER, send_len);
    return SUCCESS;
}
#endif

/**
 * @brief  数据帧处理：接收处理从MCU串口接发出的数据 原名：data_handle 接收处理从WIFI模组发出到的数据，中间曾用名mod_mcu_data_handle
 * @param[in] {offset} 数据起始位
 * @return Null
 */
/*MCU to MOD to CLOUD（a1）mod_data_handle(offset)串口数据处理*/
void mod_data_handle(unsigned short offset, void *handle) {
//    LOGD_DEBUG(TAG_UART, "Received a data frame, offset=%d", offset); //#j调试代码
#ifdef SUPPORT_MCU_FIRM_UPDATE
    unsigned char *firmware_addr = NULL;
    static unsigned short firm_size;                                            //升级包一包的大小
    static unsigned long firm_length;                                           //MCU升级文件长度
    static unsigned char firm_update_flag = 0;                                  //MCU升级标志
    unsigned long dp_len;
    unsigned char firm_flag;                                                    //升级包大小标志
#else
    unsigned short dp_len;
#endif

    unsigned char ret;
    unsigned short i, total_len;
    unsigned char cmd_type = mod_data_process_buf[offset + FRAME_TYPE];
//    unsigned char result;


#ifdef WEATHER_ENABLE
    static unsigned char isWoSend = 0;                                          //是否已经打开过天气数据, 0:否  1:是
#endif

#ifdef WIFI_TEST_ENABLE
    unsigned char rssi;
#endif

#ifdef FILE_DOWNLOAD_ENABLE
    unsigned char *file_data_addr = NULL;
    static unsigned short file_package_size = 0;                                //文件数据包一包的大小
    static unsigned char file_download_flag = 0;                                //文件下载标志
    unsigned int file_download_size = 0;
#endif

    switch (cmd_type) {/**/
        case HEART_BEAT_CMD:                                     //心跳包
            /* 作用：处理 MCU返回的响应数据，根据模组的功能进行后续处理
             * 类型：本地处理
             * 过程：模组发送 心跳检测 给MCU后，MCU返回 响应数据，
             * 模组接收到响应数据后，根据是否为首次返回 心跳包 来切发送给MCU心跳包的频率，没有收到MCU的 响应 心跳包时，
             * 频率为1秒发送一包，收到MCU的响应心跳包时，切换为15秒发送一包 */
            LOGD_DEBUG(TAG_UART, "Received a heart_beat data frame, offset=%d", offset); //#j调试代码
            /* 心跳包检测 */
            mod_heat_beat_check();
            break;

        case PRODUCT_INFO_CMD:                                  //产品信息
            /* 作用：处理 MCU返回的响应数据，根据模组的功能进行后续处理
             * 类型：转发处理（转发给平台）
             *
             * */
            LOGD_DEBUG(TAG_UART, "Received a product_info data frame, offset=%d", offset); //#j调试代码
            mod_product_info_send(handle); //产品信息上传
            break;

        case WORK_MODE_CMD:                                     //查询MCU设定的模组工作模式
            /* 作用：处理 MCU返回的响应数据，根据模组的功能进行后续处理
             * 类型：本地处理
             * 过程：模组发送 查询MCU设定的模组工作模式 给MCU后，MCU返回 响应数据，
             * 模组接收到响应数据后，根据是否为首次返回 查询MCU设定的模组工作模式 来切发送给MCU心跳包的频率，没有收到MCU的 响应 查询MCU设定的模组工作模式 时，
              */
            LOGD_DEBUG(TAG_UART, "Received a work_mode data frame, offset=%d", offset); //#j调试代码
            mod_work_mode_set(offset);  // 根据返回的MCU设定的模组工作模式，设置模组工作模式并存储到flash
            break;

#ifndef WIFI_CONTROL_SELF_MODE
        case WIFI_STATE_CMD:                                    //wifi工作状态 （设备联网状态）
            /**/
            LOGD_DEBUG(TAG_UART, "Received a wifi_state data frame, offset=%d",
                       offset); //#j调试代码：收到MCU的应答数据，打印日志，目前未做其他处理
#ifdef WEATHER_ENABLE
            if(wifi_work_state == WIFI_CONNECTED && isWoSend == 0) { //当WIFI连接成功，打开天气数据且仅一次
                mcu_open_weather();
                isWoSend = 1;
            }
#endif
            break;

        case WIFI_RESET_CMD:                                    //重置wifi(wifi返回成功)
            /**/
            //本段代码：所有逻辑交给blufi_task任务处理，判断是否为首次启动蓝牙配网，决定如何初始化和反初始化蓝牙配网
            LOGD_DEBUG(TAG_UART, "Received a WIFI_RESET_CMD data frame, offset=%d", offset); //#j调试代码
            mod_wifi_reset_handle(); //重置wifi处理
            break;
/*
 //本段代码是使用esp_blufi_adv_start函数开启广播
        {
            printf("jy system.c line 514 : Received a WIFI_RESET_CMD data frame !!! \n");//#j调试代码
            EventBits_t bit=xEventGroupGetBits(s_func_evt_grp);

            if (bit & BLUFI_INIT_FINISH_BIT){   //判断是否已经初始化完成
                //如果已经初始化完成，则开始广播(再次开始广播)
                esp_blufi_adv_start();// 开始 BluFi 广播
            } else {
                //如果从来没有进行BLUFI配网的初始化，则设置BLUFI 蓝牙配网启用标志位
                xEventGroupSetBits(s_func_evt_grp, BLUFI_START_BIT);
                g_blufi_states = TRUE; //蓝牙配网状态 ，false: blufi已关闭 true:blufi配网进行中
            }
            send_net_status_to_queue(WIFI_FAST_PROVISIONING); //发送设备联网状态触发的队列消息
            mod_uart_write_frame(WIFI_RESET_CMD, MCU_TX_VER, 0); //发送重置wifi成功，模组进入配网状态blufi
            break;
        }
*/

/*
 //本段代码是使用close_blufi函数关闭BluFi后，再次开启BluFi的代码
        {
            printf("Received a wifi_reset_cmd data frame.\n");//#j调试代码
            EventBits_t bit=xEventGroupGetBits(s_func_evt_grp);
            if (FALSE == g_blufi_states)
            {
                xEventGroupSetBits(s_func_evt_grp, BLUFI_START_BIT);
                g_blufi_states = TRUE; //蓝牙配网状态 ，false: blufi已关闭 true:blufi配网进行中
            } else {
                ret = close_blufi(); //关闭BluFi
                printf("jy system.c line 518 : close_blufi ret=%d !!! \n", ret); //#j调试代码
                xEventGroupSetBits(s_func_evt_grp, BLUFI_START_BIT);
            }
            send_net_status_to_queue(WIFI_FAST_PROVISIONING); //发送设备联网状态触发的队列消息
            mod_uart_write_frame(WIFI_RESET_CMD, MCU_TX_VER, 0); //发送重置wifi成功，模组进入配网状态blufi
            break;
        }
        */

        case WIFI_MODE_CMD:                                     //选择smartconfig/AP模式(wifi返回成功)
            /*暂不实现*/
            LOGD_DEBUG(TAG_UART, "The functionality for WIFI_MODE_CMD is not implemented, offset=%d", offset);
            break;
#endif

        case STATE_UPLOAD_CMD:                                    //状态上报 异步 （命令字：0x07）
            /* 作用：处理 MCU发送到模组的 单帧多dpid 的data_point数据，根据模组的功能进行后续处理
             * 类型：HEX转化成JSON，再上报给云端+
             * */
            LOGD_DEBUG(TAG_UART, "Received a STATE_UPLOAD_CMD data frame, offset=%d", offset); //#j调试代码
            total_len = (mod_data_process_buf[offset + LENGTH_HIGH] << 8) |
                        mod_data_process_buf[offset + LENGTH_LOW];

            /*
             * for循环解析处理mod_data_process_buf 中的包含多个 dpid 的串口通信协议数据帧，
             * 每次从数据帧中提取一个 dpid 和其对应的数据长度 (dp_len)，
             * 然后调用 mod_data_point_handle 处理该数据点。
             * 循环通过累加 dp_len + 4（4 是协议中固定的头部长度）来逐步解析多个数据点，
             * 直到处理完 total_len 指定的所有数据。  */
            for (i = 0; i < total_len;) {
                LOGD_DEBUG(TAG_UART, "i=%d", i); //#j调试代码
                dp_len = mod_data_process_buf[offset + DATA_START + i + 2] * 0x100;
                dp_len += mod_data_process_buf[offset + DATA_START + i + 3];
                LOGD_DEBUG(TAG_UART, "dp_len=%d", dp_len); //#j调试代码
                ret = mod_data_point_handle((unsigned char *) mod_data_process_buf + offset + DATA_START + i, handle);

                if (SUCCESS == ret) {
                    LOGI_DEBUG(TAG_UART, "mod_data_point_handle success, ret=%d", ret);
                } else {
                    LOGD_DEBUG(TAG_UART, "mod_data_point_handle failed, ret=%d", ret); //异常提示：提示
                }
                i += (dp_len + 4);
            }
            break;


#ifdef SUPPORT_MCU_FIRM_UPDATE
            case UPDATE_START_CMD:                                  //升级开始
                //获取升级包大小全局变量
                firm_flag = PACKAGE_SIZE;
                if (firm_flag == 0) {
                    firm_size = 256;
                } else if (firm_flag == 1) {
                    firm_size = 512;
                } else if (firm_flag == 2) {
                    firm_size = 1024;
                }

                firm_length = mod_data_process_buf[offset + DATA_START];
                firm_length <<= 8;
                firm_length |= mod_data_process_buf[offset + DATA_START + 1];
                firm_length <<= 8;
                firm_length |= mod_data_process_buf[offset + DATA_START + 2];
                firm_length <<= 8;
                firm_length |= mod_data_process_buf[offset + DATA_START + 3];

                upgrade_package_choose(PACKAGE_SIZE);
                firm_update_flag = UPDATE_START_CMD;
                break;

            case UPDATE_TRANS_CMD:                                  //升级传输
                if (firm_update_flag == UPDATE_START_CMD) {
                    //停止一切数据上报
                    stop_update_flag = ENABLE;

                    total_len =
                            (mod_data_process_buf[offset + LENGTH_HIGH] << 8) | mod_data_process_buf[offset + LENGTH_LOW];

                    dp_len = mod_data_process_buf[offset + DATA_START];
                    dp_len <<= 8;
                    dp_len |= mod_data_process_buf[offset + DATA_START + 1];
                    dp_len <<= 8;
                    dp_len |= mod_data_process_buf[offset + DATA_START + 2];
                    dp_len <<= 8;
                    dp_len |= mod_data_process_buf[offset + DATA_START + 3];

                    firmware_addr = (unsigned char *) mod_data_process_buf;
                    firmware_addr += (offset + DATA_START + 4);

                    if ((total_len == 4) && (dp_len == firm_length)) {
                        //最后一包
                        ret = mcu_firm_update_handle(firmware_addr, dp_len, 0);
                        firm_update_flag = 0;
                    } else if ((total_len - 4) <= firm_size) {
                        ret = mcu_firm_update_handle(firmware_addr, dp_len, total_len - 4);
                    } else {
                        firm_update_flag = 0;
                        ret = ERROR;
                    }

                    if (ret == SUCCESS) {
                        mod_uart_write_frame(UPDATE_TRANS_CMD, MCU_TX_VER, 0);
                    }
                    //恢复一切数据上报
                    stop_update_flag = DISABLE;
                }
                break;
#endif

#ifdef SUPPORT_GREEN_TIME
            case GET_ONLINE_TIME_CMD:                               //获取格林时间
                mcu_get_greentime((unsigned char *) (mod_data_process_buf + offset + DATA_START));
                break;
#endif

#ifdef SUPPORT_MCU_RTC_CHECK
            case GET_LOCAL_TIME_CMD:                               //获取本地时间
                mcu_write_rtctime((unsigned char *) (mod_data_process_buf + offset + DATA_START));
                break;
#endif

#ifdef WIFI_TEST_ENABLE
            case WIFI_TEST_CMD:                                     //wifi功能测试（扫描指定路由）
            result = mod_data_process_buf[offset + DATA_START];
            rssi = mod_data_process_buf[offset + DATA_START + 1];
            wifi_test_result(result, rssi);
            break;
#endif

#ifdef WEATHER_ENABLE
            case WEATHER_OPEN_CMD:                                  //打开天气服务返回
                weather_open_return_handle(mod_data_process_buf[offset + DATA_START], mod_data_process_buf[offset + DATA_START + 1]);
            break;

            case WEATHER_DATA_CMD:                                  //天气数据下发
                total_len = (mod_data_process_buf[offset + LENGTH_HIGH] << 8) | mod_data_process_buf[offset + LENGTH_LOW];
                weather_data_raw_handle((unsigned char *)mod_data_process_buf + offset + DATA_START, total_len);
            break;
#endif

#ifdef WIFI_STREAM_ENABLE
            case STREAM_TRANS_CMD:                                  //流服务
                stream_status = mod_data_process_buf[offset + DATA_START];//流服务传输返回接收
                stream_trans_send_result(stream_status);
            break;

            case MAPS_STREAM_TRANS_CMD:                             //流数据传输(支持多张地图)
                maps_stream_status = mod_data_process_buf[offset + DATA_START];//流服务传输返回接收
                maps_stream_trans_send_result(maps_stream_status);
            break;
#endif

#ifdef WIFI_CONNECT_TEST_ENABLE
            case WIFI_CONNECT_TEST_CMD:                             //wifi功能测试（连接指定路由）
                result = mod_data_process_buf[offset + DATA_START];
                wifi_connect_test_result(result);
            break;
#endif

#ifdef GET_MODULE_MAC_ENABLE
            case GET_MAC_CMD:                                       //获取模组mac
                mcu_get_mac((unsigned char *)(mod_data_process_buf + offset + DATA_START));
            break;
#endif

#ifdef GET_WIFI_STATUS_ENABLE
            case GET_WIFI_STATUS_CMD:                               //获取当前wifi联网状态
                result = mod_data_process_buf[offset + DATA_START];
                get_wifi_status(result);
            break;
#endif

#ifdef MCU_DP_UPLOAD_SYN
            case STATE_UPLOAD_SYN_RECV_CMD:                         //状态上报（同步）
                result = mod_data_process_buf[offset + DATA_START];
                get_upload_syn_result(result);
            break;
#endif

#ifdef GET_IR_STATUS_ENABLE
            case GET_IR_STATUS_CMD:                                 //红外状态通知
                result = mod_data_process_buf[offset + DATA_START];
                get_ir_status(result);
            break;
#endif

#ifdef IR_TX_RX_TEST_ENABLE
            case IR_TX_RX_TEST_CMD:                                 //红外进入收发产测
                result = mod_data_process_buf[offset + DATA_START];
                ir_tx_rx_test_result(result);
            break;
#endif

#ifdef FILE_DOWNLOAD_ENABLE
            case FILE_DOWNLOAD_START_CMD:                           //文件下载启动
                //获取文件包大小选择
                if(FILE_DOWNLOAD_PACKAGE_SIZE == 0) {
                    file_package_size = 256;
                }else if(FILE_DOWNLOAD_PACKAGE_SIZE == 1) {
                    file_package_size = 512;
                }else if(FILE_DOWNLOAD_PACKAGE_SIZE == 2) {
                    file_package_size = 1024;
                }

                file_download_size = mod_data_process_buf[offset + DATA_START];
                file_download_size = (file_download_size << 8) |  mod_data_process_buf[offset + DATA_START + 1];
                file_download_size = (file_download_size << 8) |  mod_data_process_buf[offset + DATA_START + 2];
                file_download_size = (file_download_size << 8) |  mod_data_process_buf[offset + DATA_START + 3];

                file_download_package_choose(FILE_DOWNLOAD_PACKAGE_SIZE);
                file_download_flag = FILE_DOWNLOAD_START_CMD;
            break;

            case FILE_DOWNLOAD_TRANS_CMD:                           //文件下载数据传输
                if(file_download_flag == FILE_DOWNLOAD_START_CMD) {
                    total_len = (mod_data_process_buf[offset + LENGTH_HIGH] << 8) | mod_data_process_buf[offset + LENGTH_LOW];

                    dp_len = mod_data_process_buf[offset + DATA_START];
                    dp_len <<= 8;
                    dp_len |= mod_data_process_buf[offset + DATA_START + 1];
                    dp_len <<= 8;
                    dp_len |= mod_data_process_buf[offset + DATA_START + 2];
                    dp_len <<= 8;
                    dp_len |= mod_data_process_buf[offset + DATA_START + 3];

                    file_data_addr = (unsigned char *)mod_data_process_buf;
                    file_data_addr += (offset + DATA_START + 4);

                    if((total_len == 4) && (dp_len == file_download_size)) {
                        //最后一包
                        ret = file_download_handle(file_data_addr,dp_len,0);
                        file_download_flag = 0;
                    }
                    else if((total_len - 4) <= file_package_size) {
                        ret = file_download_handle(file_data_addr,dp_len,total_len - 4);
                    }else {
                        file_download_flag = 0;
                        ret = ERROR;
                    }

                    if(ret == SUCCESS) {
                       mod_uart_write_frame(FILE_DOWNLOAD_TRANS_CMD, MCU_TX_VER, 0);
                    }
                }
            break;
#endif

#ifdef MODULE_EXPANDING_SERVICE_ENABLE
            case MODULE_EXTEND_FUN_CMD:                             //模组拓展服务
                total_len = (mod_data_process_buf[offset + LENGTH_HIGH] << 8) | mod_data_process_buf[offset + LENGTH_LOW];
                open_module_time_serve_result((unsigned char *)(mod_data_process_buf + offset + DATA_START), total_len);
            break;
#endif

#ifdef BLE_RELATED_FUNCTION_ENABLE
            case BLE_TEST_CMD:                                      //蓝牙功能性测试（扫描指定蓝牙信标）
                total_len = (mod_data_process_buf[offset + LENGTH_HIGH] << 8) | mod_data_process_buf[offset + LENGTH_LOW];
                BLE_test_result((unsigned char *)(mod_data_process_buf + offset + DATA_START), total_len);
            break;
#endif


#ifdef VOICE_MODULE_PROTOCOL_ENABLE
            case GET_VOICE_STATE_CMD:                               //获取语音状态码
                result = mod_data_process_buf[offset + DATA_START];
                get_voice_state_result(result);
            break;
            case MIC_SILENCE_CMD:                                   //MIC静音设置
                result = mod_data_process_buf[offset + DATA_START];
                set_voice_MIC_silence_result(result);
            break;
            case SET_SPEAKER_VOLUME_CMD:                            //speaker音量设置
                result = mod_data_process_buf[offset + DATA_START];
                set_speaker_voice_result(result);
            break;
            case VOICE_TEST_CMD:                                    //语音模组音频产测
                result = mod_data_process_buf[offset + DATA_START];
                voice_test_result(result);
            break;
            case VOICE_AWAKEN_TEST_CMD:                             //语音模组唤醒产测
                result = mod_data_process_buf[offset + DATA_START];
                voice_awaken_test_result(result);
            break;
            case VOICE_EXTEND_FUN_CMD:                              //语音模组扩展功能
                total_len = (mod_data_process_buf[offset + LENGTH_HIGH] << 8) | mod_data_process_buf[offset + LENGTH_LOW];
                voice_module_extend_fun((unsigned char *)(mod_data_process_buf + offset + DATA_START), total_len);
            break;
#endif

#if MOD_OTA_DEBUG_ENABLE
        case MOD_OTA_START_CMD:                         //模组固件升级检测
            LOGD_DEBUG(TAG_UART, "Received a MOD_OTA_START_CMD data frame, offset=%d", offset); //#j调试代码
            xEventGroupSetBits(s_func_evt_grp, MOD_OTA_START_BIT);//设置事件组位
            mod_uart_write_frame(MOD_OTA_START_CMD, MCU_TX_VER, 0); //发送模组固件升级开始
            break;
#endif

#if MOD_TEST_DEBUG_ENABLE
        case MOD_PROPERTY_RPT_CMD:                    //属性上报 55AA0081000080
            LOGD_DEBUG(TAG_UART, "Received a MOD_PROPERTY_RPT_CMD data frame, offset=%d", offset); //#j调试代码
            xEventGroupSetBits(s_func_evt_grp, MOD_PROPERTY_REPORT_BIT);//设置事件组位
            mod_uart_write_frame(MOD_PROPERTY_RPT_CMD, MCU_TX_VER, 0); //发送 属性上报 开始
            break;

        case MOD_GEN_QUERT_CMD:                            //生成 命令下发 hex数据 55AA0082000081
            LOGD_DEBUG(TAG_UART, "Received a MOD_GEN_QUERT_CMD data frame, offset=%d", offset); //#j调试代码
            xEventGroupSetBits(s_func_evt_grp, MOD_GEN_QUERT_BIT);//设置事件组位
            mod_uart_write_frame(MOD_GEN_QUERT_CMD, MCU_TX_VER, 0); //发送测试功能1开始
            break;

        case MOD_RST_CMD:                                           // 重启模组 55AA0083000082
            LOGD_DEBUG(TAG_UART, "Received a MOD_RST_CMD data frame, offset=%d", offset); //#j调试代码
//            xEventGroupSetBits(s_func_evt_grp, MOD_RESTART_BIT);//设置事件组位
            mod_uart_write_frame(MOD_RST_CMD, MCU_TX_VER, 0); //发送重启模组开始
            esp_restart(); //重启设备
//            break;

        case MOD_DP_VALUE_PRINTF_CMD:                     // 打印 g_dm_dp_value 数组中的数据  55AA0084000083
            LOGD_DEBUG(TAG_UART, "Received a MOD_DP_VALUE_PRINTF_CMD data frame, offset=%d", offset); //#j调试代码
            print_g_dm_dp_value(); //打印 g_dm_dp_value 数组中的数据
            break;

        case MOD_TEST_MCU_5_PROP_RPT_CMD:            // MCU/SOC+通信模组 属性上报 5属性 55AA0085000084
            LOGD_DEBUG(TAG_UART, "Received a MOD_TEST_MCU_5_PROP_RPT_CMD data frame, offset=%d", offset); //#j调试代码
            test_mcu_prop_rpt_handle(handle, prop_5_ddv, prop_5_ddv_cnt); // MCU/SOC+通信模组 属性上报 5属性
            break;

        case MOD_TEST_MCU_19_PROP_RPT_CMD:            //MCU/SOC+通信模组 属性上报 19属性  55AA0086000085
            LOGD_DEBUG(TAG_UART, "Received a MOD_TEST_MCU_19_PROP_RPT_CMD data frame, offset=%d", offset); //#j调试代码
            test_mcu_prop_rpt_handle(handle, prop_19_ddv, prop_19_ddv_cnt); // MCU/SOC+通信模组 属性上报 19属性
            break;

        case MOD_TEST_MOD_5_PROP_RPT_CMD:                // 单通信模组 属性上报 5属性 55AA0087000086
            LOGD_DEBUG(TAG_UART, "Received a MOD_TEST_MOD_5_PROP_RPT_CMD data frame, offset=%d", offset); //#j调试代码
            test_mod_prop_rpt_handle(handle, prop_5_ddv, prop_5_ddv_cnt); // 单通信模组 属性上报 5属性
            break;

        case MOD_API_RESET_DYNAMIC_CMD:                     // 重置动态注册 55AA0088000087
            LOGD_DEBUG(TAG_UART, "Received a MOD_API_RESET_DYNAMIC_CMD data frame, offset=%d", offset); //#j调试代码
            if (reset_dynamic(s_task_evt_grp) == UTILS_OK) {//重置动态属性
                vTaskDelay(pdMS_TO_TICKS(5000));
                esp_restart(); //重启设备
            } else {
                LOGE_DEBUG(TAG_UART, "reset_dynamic failed !!!");
            }
            break;

        case MOD_TEST_MOD_1_PROP_RPT_CMD:                 // 单通信模组 属性上报 1属性 55AA0089000088
            LOGD_DEBUG(TAG_UART, "Received a mod_property_rpt_cmd2 data frame, offset=%d", offset); //#j调试代码
            test_mod_prop_rpt_handle(handle, prop_1_ddv, prop_1_ddv_cnt); // 单通信模组 属性上报 1属性
            break;

        case MOD_TEST_MOD_1_EVT_RPT_CMD:                 // 单通信模组 事件上报 1事件 55AA008A000089
            LOGD_DEBUG(TAG_UART, "Received a MOD_TEST_MOD_1_EVT_RPT_CMD data frame, offset=%d", offset); //#j调试代码
            test_mod_evt_rpt_handle(handle, evt_1_ddv, evt_1_ddv_cnt); // 单通信模组 事件上报 1事件
            break;

        case MOD_TEST_MOD_2_EVT_RPT_CMD:                 // 单通信模组 事件上报 2事件 55AA008B00008A
            LOGD_DEBUG(TAG_UART, "Received a MOD_TEST_MOD_2_EVT_RPT_CMD data frame, offset=%d", offset); //#j调试代码
            test_mod_evt_rpt_handle(handle, evt_2_ddv, evt_2_ddv_cnt); // 单通信模组 事件上报 2事件
            break;

        case MOD_TEST_MOD_5_EVT_RPT_CMD:                 // 单通信模组 事件上报 5事件 55AA008C00008B
            LOGD_DEBUG(TAG_UART, "Received a MOD_TEST_MOD_5_EVT_RPT_CMD data frame, offset=%d", offset); //#j调试代码
            test_mod_evt_rpt_handle(handle, evt_5_ddv, evt_5_ddv_cnt); // 单通信模组 事件上报 5事件
            break;

        case MOD_TEST_MOD_2_EVT_PROP_RPT_CMD:          // 单通信模组 事件上报 1事件1属性 55AA008D00008C
            LOGD_DEBUG(TAG_UART, "Received a MOD_TEST_MOD_2_EVT_PROP_RPT_CMD data frame, offset=%d", offset); //#j调试代码
            test_mod_evt_rpt_handle(handle, evt_prop_2_ddv,evt_prop_2_ddv_cnt); // 单通信模组 属性+事件上报 1属性+1事件
            break;

        case MOD_TEST_MOD_WIFI_RESET_CMD:                   // 重置wifi 55AA00C80000C7
            LOGD_DEBUG(TAG_UART, "Received a MOD_TEST_MOD_BLUFI_WIFI_RESET_CMD data frame, offset=%d",
                       offset); //#j调试代码
            mod_blufi_wifi_reset_handle();                                    //重置wifi处理 API ，单通信模组
            break;

#endif

        default:
            LOGI_DEBUG(TAG_UART, "Unknown cmd_type=0x%02X", cmd_type); //#j调试代码
            break;
    }

}

/**
 * @brief  判断串口接收缓存中是否有数据
 * @param  Null
 * @return 是否有数据
 */
unsigned char with_data_rxbuff(void) {
    if (rx_buf_in != rx_buf_out)
        return 1;
    else
        return 0;
}

/**
 * @brief  读取队列1字节数据
 * @param  Null
 * @return Read the data
 */
unsigned char take_byte_rxbuff(void) {
//    unsigned char value;
    unsigned char value = 0; //#j

    if (rx_buf_out != rx_buf_in) {
        //有数据
        if (rx_buf_out >= (unsigned char *) (mod_uart_rx_buf + sizeof(mod_uart_rx_buf))) {
            //数据已经到末尾
            rx_buf_out = (unsigned char *) (mod_uart_rx_buf);
        }

        value = *rx_buf_out++;
    }

    return value;
}

