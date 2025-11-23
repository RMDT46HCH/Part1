#ifndef LED_H
#define LED_H

#include "bsp_gpio.h"
#include "bsp_tim.h"
#include "bsp_pwm.h"
#include <stdint.h>

#define  LED_NUM 4

//如果需要使用呼吸灯，只用在原来的基础上加LED_BREATH
//如：LED_FLOW|LED_BREATH
typedef enum
{
    LED_DARK=0b0000,
    LED_FLOW=0b0001,
    LED_LIGHT=0b0010,
    LED_BLINK=0b0011,
    LED_BREATH=0b0100,
}Led_Work_Mode_e;

//如果我们需要在原来的基础上加呼吸灯
// 只用LED_B_G_R|LED_M 即可
typedef enum
{
    LED_NONE=0b00000,
    LED_B=0b00001,
    LED_G=0b00010,
    LED_R=0b00100,
    LED_B_G=0b0011,
    LED_B_R=0b0101,
    LED_G_R=0b0110,
    LED_B_G_R=0b0111,
    LED_M=0b01000,
}Led_Type_Mode_e;

typedef struct
{
    uint32_t last_update_time;
    uint8_t current_led;
}Flow_Led_s;

typedef struct
{

    uint8_t breath_direction;  // 
    float breath_duty;         // 
    float breath_step;         // 
    uint16_t breath_interval;  // (ms)
    uint32_t breath_counter;   
}Breath_Led_s;

/* Led实例结构体定义 */
typedef struct
{
    Led_Work_Mode_e work_mode;
    Led_Type_Mode_e type_mode;

    GPIOInstance *led_gpio[LED_NUM];

    TIMInstance  *led_tim;
    Flow_Led_s flow_led;
    uint32_t led_tim_counters[LED_NUM];
    uint16_t led_period[LED_NUM];

    PWMInstance  *breath_led_pwm;
    Breath_Led_s breath_led;
} LedInstance;

/* Led初始化配置 */
typedef struct
{
    Led_Work_Mode_e work_mode;
    Led_Type_Mode_e type_mode;

    GPIO_Init_Config_s led_gpio_init_config[LED_NUM];
    Flow_Led_s flow_led;

    TIM_Init_Config_s led_tim_init_config;
    uint16_t led_period[LED_NUM];

    PWM_Init_Config_s breath_led_pwm_init_config;
    Breath_Led_s breath_led_config;
} Led_Init_Config_s;

LedInstance *LedRegister(Led_Init_Config_s *config);
void LedSetType(LedInstance *_instance,Led_Type_Mode_e type_mode);
void LedSetMode(LedInstance *_instance, Led_Work_Mode_e state); 
void LedTask(LedInstance *_instance);
void SetLedPeriod(uint16_t ledb_period,uint16_t ledg_period,uint16_t ledr_period);

#endif // !LED_H
