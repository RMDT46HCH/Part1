#include "led.h"
#include "bsp_gpio.h"
#include "cmsis_os2.h"
#include "stdlib.h"
#include "string.h"
#include <stdint.h>

#include "cmsis_os.h"
#include "queue.h"

static LedInstance *led_instance;

static Led_Init_Config_s led_config = {
    .led_gpio_init_config = {
        [0] = {.GPIO_Pin = GPIO_PIN_5, .GPIOx = GPIOA},
        [1] = {.GPIO_Pin = GPIO_PIN_6, .GPIOx = GPIOA},
        [2] = {.GPIO_Pin = GPIO_PIN_7, .GPIOx = GPIOA},
        [3] = {.GPIO_Pin = GPIO_PIN_0, .GPIOx = GPIOB},
    },
    .work_mode = LED_DARK,
    .type_mode = LED_B|LED_G|LED_R,
};

osThreadId_t              led_TaskHandle;
const osThreadAttr_t led_Task_attributes = {
  .name = "led_Task",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};

static QueueHandle_t led_queue;


LedInstance *LedRegister(QueueHandle_t queue)
{
    LedInstance *instance = (LedInstance *)malloc(sizeof(LedInstance));
    memset(instance, 0, sizeof(LedInstance));
    
    for(int i = 0; i < LED_NUM; i++) 
    {
        instance->led_gpio[i] = GPIORegister(&led_config.led_gpio_init_config[i]);
    }

    if (queue != NULL) 
    {
        instance->event_queue = queue;
    }

    led_TaskHandle = osThreadNew(LedTask, (void*)instance, &led_Task_attributes);
    instance->work_mode = led_config.work_mode;
    instance->type_mode = led_config.type_mode;
    instance->flow_led = led_config.flow_led;

    led_instance = instance;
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

/************************队列操作函数************************/

/**
* @brief 发送LED事件到队列
*/

void LedSendEventToQueue(LedInstance *instance, Led_Event_t *event)
{
    if (instance == NULL || instance->event_queue == NULL || event == NULL) {
        return;
    }
    
    event->timestamp = HAL_GetTick();
    
    if (xQueueSend(instance->event_queue, event, 0) != pdTRUE) {
        // 队列已满，可以处理错误
    }
}
 
/**
* @brief 从队列接收LED事件
*/
BaseType_t LedReceiveEventFromQueue(LedInstance *instance, Led_Event_t *event, TickType_t wait_time)
{
    if (instance == NULL || instance->event_queue == NULL || event == NULL) {
        return pdFALSE;
    }
    
    return xQueueReceive(instance->event_queue, event, wait_time);
}


/**
* @brief 发送设置模式事件
*/
void LedSendModeEvent(LedInstance *instance, Led_Work_Mode_e mode)
{
    if (instance == NULL) return;
    
    Led_Event_t event = {
        .type = LED_EVENT_SET_MODE,
        .data.work_mode = mode,
        .timestamp = 0
    };
    LedSendEventToQueue(instance, &event);
}
 
/**
* @brief 发送设置类型事件
*/
void LedSendTypeEvent(LedInstance *instance, Led_Type_Mode_e type)
{
    if (instance == NULL) return;
    
    Led_Event_t event = {
        .type = LED_EVENT_SET_TYPE,
        .data.type_mode = type,
        .timestamp = 0
    };
    
    LedSendEventToQueue(instance, &event);
}
 


void LedTask(void *argument)
{
    LedInstance *led = (LedInstance *)argument;
    Led_Event_t event;

    for (;;) 
    {
        // 处理队列事件（非阻塞）
        while (LedReceiveEventFromQueue(led, &event, 0) == pdTRUE) 
        {
            switch (event.type) 
            {
                case LED_EVENT_SET_MODE:
                    LedSetMode(led, event.data.work_mode);
                    break;
                    
                case LED_EVENT_SET_TYPE:
                    LedSetType(led, event.data.type_mode);
                    break;
                default:
                    break;
            }
            switch (led->work_mode)
            {
                case LED_DARK:
                    LedDark(led);
                    break;
                case LED_LIGHT:
                    LedLight(led);
                    break;
                case LED_FLOW:
                    LedFlow(led);
                    break;
                default:
                    break;
            }
        }
        osDelay(20);
    }
}


