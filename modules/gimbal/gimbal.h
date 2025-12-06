#ifndef GIMBAL_H
#define GIMBAL_H

#include "servo_motor.h"
#include <stdint.h>

typedef enum 
{
    GIMBAL_EVENT_MOVE_ANGLE = 0,    // 设置工作模式
    GIMBAL_EVENT_STOP,        // 设置播放模式
}Gimbal_Event_Type_e;



// BUZZER事件结构体
typedef struct 
{
    Gimbal_Event_Type_e type;     // 事件类型
    //为了节省内存，写成union
    union 
    {
        float yaw_angle;
        float pitch_angle;
    } data;
    uint32_t timestamp;                // 时间戳
} Gimbal_Event_t;







typedef struct {

    ServoInstance *servo[2];
    QueueHandle_t event_queue;
} GimbalInstance;

GimbalInstance *GimbalRegister(QueueHandle_t queue);
void GimbalSendMoveAngleEvent(GimbalInstance *instance, uint8_t yaw_angle,uint8_t pitch_angle);
void GimbalSendStopEvent(GimbalInstance *instance, uint8_t angle[2]);

void GimbalTask(void *argument);
#endif // DEBUG
