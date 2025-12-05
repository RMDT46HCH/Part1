#ifndef ROBOT_H
#define ROBOT_H

#include "stdint.h"

typedef struct
{
    float yaw_angle;  
    float pitch_angle;
}Gimbal_Ctrl_Cmd_s;


















// 按键控制模式
typedef enum {
    KEY_INIT_MODE = 0,
    KEY_SEND_MODE,
    KEY_RECEIVE_MODE,
    KEY_BUY_BULLET_MODE,
} Key_Mode_e;

// 遥控器控制模式
typedef enum {
    KEY_MODE = 0,
    REMOTE_GIMBAL_MODE,
    REMOTE_BUY_MODE,
} Remote_Mode_e;

typedef struct
{
    float angle[2];  
}Gimbal_Data_t;

typedef struct
{
    uint16_t need_num;
    uint16_t need_50_num;
    uint8_t finish_50_flag;
    uint16_t need_100_num;
    uint16_t add_num;
    uint16_t position_x;
    uint16_t position_y;
}Bullet_t;

void RobotInit(void);
void RobotTask(void *argument);

#endif