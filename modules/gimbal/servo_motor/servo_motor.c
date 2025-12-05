#include "servo_motor.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "queue.h"
#include "cmsis_os.h"

static ServoInstance *servo_instance[SERVO_DEVICE_CNT] = {NULL};
static uint8_t idx = 0;

Servo_Init_Config_s servo_config[2] =
{
    //yaw
    {
            .servo_pwm_config ={
                .htim = &htim1,
                .channel = TIM_CHANNEL_1,
            },
            .servo_type = SERVO_180,
            .init_angle = 90.0f,
            .servo_id = 0,
        },
    //pitch
    {
            .servo_pwm_config ={
                .htim = &htim1,
                .channel = TIM_CHANNEL_2,
            },
            .servo_type = SERVO_180,
            .init_angle = 90.0f,
            .servo_id = 1,
        }
};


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

static void SetServoAngle(ServoInstance *servo, float angle)
{
    float duty = AngleToDuty(servo, angle);
    PWMSetDutyRatio(servo->servo_pwm, duty);
}

ServoInstance *ServoRegister()
{
    ServoInstance *servo = (ServoInstance *)malloc(sizeof(ServoInstance));
    memset(servo, 0, sizeof(ServoInstance));

    servo->servo_pwm = PWMRegister(&servo_config[idx].servo_pwm_config);

    servo->servo_type = servo_config[idx].servo_type;
    SetServoRange(servo);

    // 注册PWM实例
    servo->target_angle = servo_config[idx].init_angle;
    servo->state = SERVO_MOVE;
    servo->last_update_time = 0;
    servo->need_update = 0;

    // 立即设置到初始角度
    SetServoAngle(servo, servo->target_angle);
    servo_instance[idx++] = servo;
    return servo;
}


void ServoMove(ServoInstance *servo, float angle)
{
    // 限制角度范围
    if (angle < servo->range.min_angle) angle = servo->range.min_angle;
    if (angle > servo->range.max_angle) angle = servo->range.max_angle;
    
    servo->target_angle = angle;
    SetServoAngle(servo, angle);
    servo->state = SERVO_MOVE;
    servo->need_update = 0;
}

/* 停止运动 */
void ServoStop(ServoInstance *servo)
{
    servo->state = SERVO_STOPPED;
    servo->need_update = 0;
}