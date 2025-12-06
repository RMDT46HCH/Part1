#ifndef _BUY_BULLET_DEVICE_H_
#define _BUY_BULLET_DEVICE_H_

#include "bsp_gpio.h"
#include "cmsis_os.h"
#include "queue.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>



// 事件类型
typedef enum {
    BULLET_EVENT_SET_NUM = 0,    // 设置工作模式
    BULLET_EVENT_BUY,        // 设置LED类型
} Bullet_Event_Type_e;

typedef enum
{
    NONE,
    BULLET_MODE_ADD,
    BULLET_MODE_SUB,
    BULLET_MODE_CONFIRM,
}Bullet_mode_e;

// 事件结构体
typedef struct {
    Bullet_Event_Type_e type;     // 事件类型
    //为了节省内存，写成union
    union 
    {
        Bullet_mode_e mode;
        uint16_t add_num;
        uint16_t sub_num;
    } data;
    uint32_t timestamp;                // 时间戳
} Bullet_Event_t;




typedef struct
{
    QueueHandle_t event_queue;

    uint16_t need_num;
    uint16_t need_50_num;
    uint8_t  finish_50_flag;
    uint16_t need_100_num;
    uint16_t add_num;

    uint16_t position_x;
    uint16_t position_y;
}BulletDeviceInstance;


BulletDeviceInstance *BulletDeviceRegister(QueueHandle_t queue);
void BuyBulletDeviceTask(void * argument);
void BulletSendBuyEvent(BulletDeviceInstance *instance, uint16_t mode);
void BulletSendSetNumEvent(BulletDeviceInstance *instance, uint16_t add_num,uint16_t sub_num);
void BulletSendReSetNumEvent(BulletDeviceInstance *instance);

void BuyBulletDeviceTask();
#endif