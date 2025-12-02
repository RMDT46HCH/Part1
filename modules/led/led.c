#include "led.h"
#include "bsp_gpio.h"
#include "bsp_pwm.h"
#include "stdlib.h"
#include "stm32f1xx_hal_def.h"
#include "stm32f1xx_hal_gpio.h"
#include "string.h"
#include "tim.h"
#include <stdint.h>

static LedInstance *led;

static Led_Init_Config_s led_config = {
    .led_gpio_init_config = {
        [0] = {.GPIO_Pin = GPIO_PIN_5, .GPIOx = GPIOA},
        [1] = {.GPIO_Pin = GPIO_PIN_6, .GPIOx = GPIOA},
        [2] = {.GPIO_Pin = GPIO_PIN_7, .GPIOx = GPIOA},
        [3] = {.GPIO_Pin = GPIO_PIN_0, .GPIOx = GPIOB},

    },
};

LedInstance *LedRegister(Led_Init_Config_s *config)
{
    LedInstance *instance = (LedInstance *)malloc(sizeof(LedInstance));
    memset(instance, 0, sizeof(LedInstance));
    
    for(int i = 0; i < LED_NUM; i++) {
        instance->led_gpio[i] = GPIORegister(&led_config.led_gpio_init_config[i]);
    }
    
    instance->led_tim = TIMRegister(&led_config.led_tim_init_config);
        
    memcpy(instance->led_period, config->led_period, sizeof(instance->led_period));
    instance->breath_led = config->breath_led_config;
    instance->work_mode = config->work_mode;
    instance->type_mode = config->type_mode;
    instance->flow_led = config->flow_led;
    
    led = instance;
    return instance;
}

void LedSetType(LedInstance *_instance, Led_Type_Mode_e type_mode)
{
    _instance->type_mode = type_mode;
}

void LedSetMode(LedInstance *_instance, Led_Work_Mode_e state)
{   
    _instance->work_mode = state;
}

static void LedDark(LedInstance *_instance)
{
    if(_instance == NULL) return;
    
    // 熄灭所有LED
    for(int i = 0; i < 4; i++) {
        if(_instance->led_gpio[i]) {
            GPIOSet(_instance->led_gpio[i]); 
        }
    }
}

static void LedLight(LedInstance *_instance)
{
    if(_instance == NULL) return;
    
    // 点亮所有LED（根据type_mode）
    if(_instance->type_mode & LED_B) 
    {
        GPIOReset(_instance->led_gpio[0]);  // LED0常亮
    }
    else
    {
        GPIOSet(_instance->led_gpio[0]);
    }

    if(_instance->type_mode & LED_G) 
    {
        GPIOReset(_instance->led_gpio[1]);
    }
    else
    {
        GPIOSet(_instance->led_gpio[1]);
    }
    if(_instance->type_mode & LED_R) 
    {
        GPIOReset(_instance->led_gpio[2]);
    }
    else
    {
        GPIOSet(_instance->led_gpio[2]);
    }
}

static void LedFlow(LedInstance *_instance)
{
    if(_instance == NULL) return;
    
    uint32_t current_time = HAL_GetTick();
    
    if(current_time - _instance->flow_led.last_update_time >= 300) {
        _instance->flow_led.last_update_time = current_time;
        
        // 熄灭所有流水灯（LED1, LED2, LED3）
        for(int i = 0; i < 3; i++) {
            if(_instance->led_gpio[i]) {
                GPIOSet(_instance->led_gpio[i]);
            }
        }

        // 点亮当前流水灯
        if(_instance->led_gpio[_instance->flow_led.current_led ]) {
            GPIOReset(_instance->led_gpio[_instance->flow_led.current_led ]);
        }
        
        _instance->flow_led.current_led++;
        if(_instance->flow_led.current_led >= 3) {
            _instance->flow_led.current_led = 0;
        }
    }
}

void LedTask(LedInstance *_instance)
{
    switch(_instance->work_mode & ~LED_BREATH) 
    {
        case LED_LIGHT:
            LedLight(_instance);
            _instance->led_tim->callback = NULL;
            break;
        case LED_DARK:
            LedDark(_instance);
            _instance->led_tim->callback = NULL;
            break;
        case LED_FLOW:
            LedFlow(_instance);
            break;
        default:
            break;
    }
}

void SetLedPeriod(uint16_t ledb_period, uint16_t ledg_period, uint16_t ledr_period)
{
    led->led_period[0] = ledb_period;
    led->led_period[1] = ledg_period;
    led->led_period[2] = ledr_period;
}