/**********************************Copyright (c)**********************************
**                       版权所有 (C), 2015-2020，intelligent iot
**
**
**
*********************************************************************************/
/**
 * @file    wifi.h
 * @author  intelligent iot
 * @version v1.0.0
 * @date    2024.7.23
 * @brief   用户无需关心该文件实现内容
 */



#ifndef __WIFI_H_
#define __WIFI_H_

//#include "stm32f1xx.h"
#include "stdio.h"
#include "string.h"
#include "protocol.h"
#include "system.h"
#include "mod_api.h"
#include "esp_log.h"
#include "utils.h"
#include "log_tags.h"

#include "driver/uart.h"
//#include "uart.h"


//=============================================================================
//定义常量
//如果编译发生错误: #40: expected an identifier  DISABLE = 0, 类似这样的错误提示，可以包含头文件 #include "stm32f1xx.h" 来解决
//=============================================================================
#ifndef TRUE
#define      TRUE                1
#endif

#ifndef FALSE
#define         FALSE            0
#endif

#ifndef NULL
#define         NULL             ((void *) 0)
#endif

#ifndef SUCCESS
#define         SUCCESS          1
#endif

#ifndef ERROR
#define         ERROR            0
#endif

#ifndef INVALID
#define         INVALID          0xFF
#endif

#ifndef ENABLE
#define         ENABLE           1
#endif

#ifndef DISABLE
#define         DISABLE          0
#endif

#define CODE_SUCCESS 200

//=============================================================================
//dp数据点类型
//=============================================================================
#define         DP_TYPE_RAW                     0x00        //RAW 类型
#define         DP_TYPE_BOOL                    0x01        //bool 类型
#define         DP_TYPE_VALUE                   0x02        //value 类型
#define         DP_TYPE_STRING                  0x03        //string 类型
#define         DP_TYPE_ENUM                    0x04        //enum 类型
#define         DP_TYPE_BITMAP                  0x05        //fault 类型

//=============================================================================
//dp功能类型
//=============================================================================
#define         DP_FUNC_TYPE_PROPERTY   0x00        //属性
#define         DP_FUNC_TYPE_EVENT           0x01        //事件
#define         DP_FUNC_TYPE_SERVICE        0x02        //服务
#define         DP_FUNC_TYPE_EVT_IDENT_PROP 0x03        //事件标识属性
#define         DP_FUNC_TYPE_SRV_IDENT_PROP 0x04        //服务标识属性

//事件类型    alert(告警) | release(解除) | info(信息)
//=============================================================================
#define         DP_EVENT_TYPE_ALERT            0x00          //告警
#define         DP_EVENT_TYPE_INFO               0x01         //信息
#define         DP_EVENT_TYPE_ERROR            0x02         //错误
#define         DP_EVENT_TYPE_RELEASE         0x03         //解除

//=============================================================================
//WIFI工作状态
//=============================================================================
#define         SMART_CONFIG_STATE              0x00
#define         AP_STATE                        0x01
#define         WIFI_NOT_CONNECTED              0x02
#define         WIFI_CONNECTED                  0x03
#define         WIFI_CONN_CLOUD                 0x04
#define         WIFI_LOW_POWER                  0x05
#define         SMART_AND_AP_STATE              0x06
#define         WIFI_SATE_UNKNOW                0xff
//=============================================================================
//wifi配网的方式
//=============================================================================
#define         SMART_CONFIG                    0x0
#define         AP_CONFIG                       0x1

//=============================================================================
//wifi复位状态
//=============================================================================
#define         RESET_WIFI_ERROR                0
#define         RESET_WIFI_SUCCESS              1

//=============================================================================
//wifi配置复位状态
//=============================================================================
#define         SET_WIFICONFIG_ERROR            0
#define         SET_WIFICONFIG_SUCCESS          1

//=============================================================================
//MCU固件升级状态
//=============================================================================
#define         FIRM_STATE_UN_SUPPORT           0x00                            //不支持 MCU 升级
#define         FIRM_STATE_WIFI_UN_READY        0x01                            //模组未就绪
#define         FIRM_STATE_GET_ERROR            0x02                            //云端升级信息查询失败
#define         FIRM_STATE_NO                   0x03                            //无需升级（云端无更新版本）
#define         FIRM_STATE_START                0x04                            //需升级，等待模组发起升级操作

//=============================================================================
//WIFI和mcu的工作方式 
//=============================================================================
#define         UNION_WORK                  0x0                             //mcu模组与wifi配合处理
#define         WIFI_ALONE                      0x1                             //wifi模组自处理

//=============================================================================
//系统工作模式
//=============================================================================
#define         NORMAL_MODE                  0x00                          //正常工作状态
#define         FACTORY_MODE                  0x01                           //工厂模式
#define         UPDATE_MODE                    0x02                            //升级模式

//=============================================================================
//配网方式选择
//=============================================================================
#define         CONFIG_MODE_DEFAULT             "0"                        //默认配网方式
#define         CONFIG_MODE_LOWPOWER        "1"                       //低功耗配网方式
#define         CONFIG_MODE_SPECIAL                "2"                       //特殊配网方式

//=============================================================================
//应答方式 jy
//=============================================================================
#define ACK_REQUIRED 1  // 需要应答
#define ACK_NOT_REQUIRED 0  // 不需要应答

/**
 * @remark 名称后面的 _t 通常是一种类型标记（type tag）的约定。它用于表示这是一个自定义的数据类型。
 */

//=============================================================================
//下发命令
//=============================================================================

typedef struct {
    unsigned char dp_id;                              //dp序号
    unsigned char dp_type;                           //dp数据类型
} dp_seq_type_map_t;

typedef struct {
    uint8_t dpid;        // DP序列ID
    const char *key; // 键名字符串
} dp_seq_key_map_t;


//=============================================================================
//功能类型
//=============================================================================
typedef struct {
    unsigned char dp_id;                              //dp序号
    unsigned char dp_func_type;                 //dp功能类型
} dp_func_type_map_t;

#endif
