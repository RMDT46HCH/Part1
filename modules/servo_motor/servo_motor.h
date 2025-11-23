#ifndef SERVO_H
#define SERVO_H

#include "bsp_pwm.h"
#include "stdint.h"

#define SERVO_DEVICE_CNT 2  // 最大支持的舵机实例数量
#define min_duty  0.025f    // 0.5ms / 20ms
#define max_duty  0.125f     // 2.5ms / 20ms

// 舵机类型
typedef enum {
    SERVO_90,
    SERVO_180, 
    SERVO_270,
    SERVO_360
} ServoType;

// 舵机范围
typedef struct {
    float min_angle;
    float max_angle;
} ServoRange;

// 舵机状态
typedef enum {
    SERVO_IDLE,
    SERVO_MOVING,
    SERVO_STOPPED
} ServoState;

// 舵机实例
typedef struct ServoInstance {
    PWMInstance *servo_pwm;
    ServoType servo_type;
    ServoRange range;
    ServoState state;
    
    float current_angle;    // 当前角度
    float target_angle;    // 目标角度
    float smooth_step;     // 平滑步进值
    
    uint32_t last_update_time;  // 上次更新时间
    uint8_t need_update;        // 需要更新标志
} ServoInstance;

// 初始化配置
typedef struct {
    PWM_Init_Config_s servo_pwm_config;
    ServoType servo_type;
    float init_angle;
    float smooth_step;
} Servo_Init_Config_s;

// 函数声明
ServoInstance *ServoRegister(Servo_Init_Config_s *config);
void ServoMove(ServoInstance *servo, float angle);
void ServoMoveImmediate(ServoInstance *servo, float angle);
void ServoStop(ServoInstance *servo);
void ServoSetSmoothStep(ServoInstance *servo, float step_angle);
void ServoUpdate(ServoInstance *servo);
uint8_t IsServoMoving(ServoInstance *servo);
void ServoTask(void);

#endif