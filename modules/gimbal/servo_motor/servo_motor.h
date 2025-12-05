#ifndef SERVO_H
#define SERVO_H

#include "bsp_pwm.h"
#include "stdint.h"
#include <stdint.h>
#include "cmsis_os.h"
#include "queue.h"
#define SERVO_DEVICE_CNT 2  // 最大支持的舵机实例数量
#define min_duty  0.025f    // 0.5ms / 20ms
#define max_duty  0.125f     // 2.5ms / 20ms

// 平滑移动参数
#define SMOOTH_MOVE_STEP 2.0f      // 每次移动步进角度(°)
#define MIN_ANGLE_CHANGE 1.0f      // 最小角度变化阈值
#define UPDATE_INTERVAL_MS 14      // 遥控器更新间隔
#define YAW_ID 0
#define PITCH_ID 1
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
    SERVO_MOVE,
    SERVO_STOPPED
} ServoState;





// 舵机实例
typedef struct {
    PWMInstance *servo_pwm;
    uint8_t servo_id;

    ServoType servo_type;
    ServoRange range;
    ServoState state;
    
    float target_angle;    // 目标角度
    
    uint32_t last_update_time;  // 上次更新时间
    uint8_t need_update;        // 需要更新标志


} ServoInstance;



// 初始化配置
typedef struct {
    PWM_Init_Config_s servo_pwm_config;
    ServoType servo_type;
    float init_angle;
    float smooth_step;
    uint8_t servo_id;
} Servo_Init_Config_s;

// 函数声明
void ServoMove(ServoInstance *servo, float angle);
void ServoStop(ServoInstance *servo);
void ServoUpdate(ServoInstance *servo);
uint8_t IsServoMoving(ServoInstance *servo);
void ServoTask(void);
ServoInstance *ServoRegister();

#endif