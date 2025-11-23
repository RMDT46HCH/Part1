#include "servo_motor.h"
#include <string.h>
#include <stdlib.h>
#include <math.h>

static ServoInstance *servo_instance[SERVO_DEVICE_CNT] = {NULL};
static uint8_t idx = 0;



// 平滑移动参数
#define SMOOTH_MOVE_STEP 2.0f      // 每次移动步进角度(°)
#define MIN_ANGLE_CHANGE 1.0f      // 最小角度变化阈值
#define UPDATE_INTERVAL_MS 14      // 遥控器更新间隔

static void SetServoRange(ServoInstance *servo)
{
    if(servo->servo_type == SERVO_90)
    {
        servo->range.min_angle = 0;
        servo->range.max_angle = 90;
    }
    else if (servo->servo_type == SERVO_180)
    {
        servo->range.min_angle = 0;
        servo->range.max_angle = 180;
    }
    else if(servo->servo_type == SERVO_270)
    {
        servo->range.min_angle = 0;
        servo->range.max_angle = 270;
    }
    else
    {
        servo->range.min_angle = 0;
        servo->range.max_angle = 360;
    }
}

/* 角度转占空比 */
static float AngleToDuty(ServoInstance *servo, float angle)
{    
    // 限制角度在范围内
    if (angle < servo->range.min_angle)
    {
        angle = servo->range.min_angle;
    }
    if (angle > servo->range.max_angle)
    {
        angle = servo->range.max_angle;
    }
    
    // 线性映射: 角度 -> 占空比
    float ratio = (angle - servo->range.min_angle) / (servo->range.max_angle - servo->range.min_angle);
    return min_duty + ratio * (max_duty - min_duty);
}

static void SetServoAngleImmediate(ServoInstance *servo, float angle)
{
    servo->current_angle = angle;
    float duty = AngleToDuty(servo, angle);
    PWMSetDutyRatio(servo->servo_pwm, duty);
}

ServoInstance *ServoRegister(Servo_Init_Config_s *config)
{
    ServoInstance *servo = (ServoInstance *)malloc(sizeof(ServoInstance));
    memset(servo, 0, sizeof(ServoInstance));

    // 注册PWM实例
    servo->servo_pwm = PWMRegister(&config->servo_pwm_config);
    servo->servo_type = config->servo_type;
    SetServoRange(servo);
    servo->current_angle = config->init_angle;
    servo->target_angle = config->init_angle;
    servo->state = SERVO_IDLE;
    servo->smooth_step = (config->smooth_step > 0) ? config->smooth_step : SMOOTH_MOVE_STEP;
    servo->last_update_time = 0;
    servo->need_update = 0;

    // 立即设置到初始角度
    SetServoAngleImmediate(servo, servo->current_angle);

    servo_instance[idx++] = servo;
    return servo;
}

/* 平滑移动到目标角度（非阻塞） */
void ServoMove(ServoInstance *servo, float angle)
{
    // 限制角度范围
    if (angle < servo->range.min_angle) angle = servo->range.min_angle;
    if (angle > servo->range.max_angle) angle = servo->range.max_angle;
    
    // 如果目标角度变化很小，忽略
    if(fabsf(angle - servo->target_angle) < MIN_ANGLE_CHANGE) {
        return;
    }
    
    servo->target_angle = angle;
    servo->state = SERVO_MOVING;
    servo->need_update = 1;  // 标记需要更新
}

/* 立即移动到目标角度（非阻塞） */
void ServoMoveImmediate(ServoInstance *servo, float angle)
{
    // 限制角度范围
    if (angle < servo->range.min_angle) angle = servo->range.min_angle;
    if (angle > servo->range.max_angle) angle = servo->range.max_angle;
    
    servo->target_angle = angle;
    servo->current_angle = angle;
    SetServoAngleImmediate(servo, angle);
    servo->state = SERVO_IDLE;
    servo->need_update = 0;
}

/* 停止运动 */
void ServoStop(ServoInstance *servo)
{
    servo->state = SERVO_STOPPED;
    servo->need_update = 0;
}

/* 设置平滑步进值 */
void ServoSetSmoothStep(ServoInstance *servo, float step_angle)
{
    servo->smooth_step = step_angle;
}

/* 检查舵机是否在移动 */
uint8_t IsServoMoving(ServoInstance *servo)
{
    return (servo->state == SERVO_MOVING);
}

/* 非阻塞更新单个舵机状态 */
void ServoUpdate(ServoInstance *servo)
{
    if (servo->state != SERVO_MOVING || !servo->need_update) {
        return;
    }
    
    // 检查角度变化是否足够小
    float angle_diff = servo->target_angle - servo->current_angle;
    
    if (fabsf(angle_diff) < MIN_ANGLE_CHANGE)
    {
        // 角度变化很小，直接到达目标
        SetServoAngleImmediate(servo, servo->target_angle);
        servo->state = SERVO_IDLE;
        servo->need_update = 0;
        return;
    }
    
    // 平滑移动：每次移动一个步进
    float move_step = (angle_diff > 0) ? servo->smooth_step : -servo->smooth_step;
    
    // 如果剩余角度小于步进值，直接到达目标
    if (fabsf(angle_diff) <= servo->smooth_step)
    {
        SetServoAngleImmediate(servo, servo->target_angle);
        servo->state = SERVO_IDLE;
        servo->need_update = 0;
    }
    else
    {
        // 移动一个步进
        float new_angle = servo->current_angle + move_step;
        SetServoAngleImmediate(servo, new_angle);
        
        // 检查是否到达目标（考虑浮点误差）
        if (fabsf(new_angle - servo->target_angle) < MIN_ANGLE_CHANGE)
        {
            SetServoAngleImmediate(servo, servo->target_angle);
            servo->state = SERVO_IDLE;
            servo->need_update = 0;
        }
    }
    
    // 重置更新标志，等待下次遥控器数据
    servo->need_update = 0;
}

/* 非阻塞更新所有舵机状态 */
void ServoTask(void)
{
    for (int i = 0; i < idx; i++)
    {
        if (servo_instance[i] != NULL)
        {
            ServoUpdate(servo_instance[i]);
        }
    }
}
