#include "key.h"
#include <stdlib.h>
#include "bsp_gpio.h"
#include "string.h"
#include "cmsis_os.h"
#include "queue.h"

// 默认配置
Key_Init_Config_s config = {
    .key_init_config = {
        .GPIOx = GPIOA,
        .GPIO_Pin = GPIO_PIN_4,
        .exti_mode = GPIO_EXTI_MODE_FALLING,
    },
};

static KeyInstance *key_instance;

osThreadId_t              key_TaskHandle;
const osThreadAttr_t key_Task_attributes = {
  .name = "key_Task",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};

static QueueHandle_t key_queue;

/************************按键处理************************/
static void RecordKeyPress(GPIOInstance *gpio)
{
    if (key_instance != NULL) {
        key_instance->key_pressed = 1;
        key_instance->key_press_time = HAL_GetTick();
    }
}

KeyInstance *KeyRegister(QueueHandle_t queue)
{
    KeyInstance *instance = (KeyInstance *)malloc(sizeof(KeyInstance));
    if (instance == NULL) {
        return NULL;
    }
    
    memset(instance, 0, sizeof(KeyInstance));
    instance->key_gpio = GPIORegister(&config.key_init_config);
    
     // 设置队列
    if (queue != NULL) 
    {
        instance->event_queue = queue;
    }

    key_TaskHandle = osThreadNew(KeyTask, (void*)instance, &key_Task_attributes);

    if (instance->key_gpio != NULL) {
        instance->key_gpio->gpio_callback = RecordKeyPress;
    }
    
    key_instance = instance;
    return instance;
}

/**
* @brief 发送按键事件到队列
*/
void KeyEventSendToQueue(KeyInstance *key, key_event_type_e event_type)
{
    if (key == NULL || key->event_queue == NULL) {
        return;
    }

    Key_Event_t event = {
    .type = event_type,
    .timestamp = HAL_GetTick(),
    .press_count = (event_type == KEY_EVENT_SHORT_PRESS) ? 
                key->key_short_press_count : key->key_long_press_count
    };

    // 发送到队列
    xQueueSend(key->event_queue, &event, 0);
}





/**
 * @brief 从队列接收按键事件
 */
 BaseType_t KeyEventReceiveFromQueue(KeyInstance *key, Key_Event_t *event, TickType_t wait_time)
 {
     if (key == NULL || key->event_queue == NULL || event == NULL) {
         return pdFALSE;
     }
     
     return xQueueReceive(key->event_queue, event, wait_time);
 }


 

void KeyTask(void *argument)
{
    KeyInstance *key = (KeyInstance *)argument;
    for (;;) 
    {
        // 读取当前电平状态（假设低电平为按下）
        uint8_t current_pin_state = GPIO_ReadPin(key->key_gpio);
        if (key->key_pressed) 
        {
            // 有按键按下事件
            uint32_t press_duration = HAL_GetTick() - key->key_press_time;
            
            // 消抖处理
            if (press_duration >= REAL_KEY_PRESS_TIME) 
            {
                // 检查当前引脚状态确认按键是否仍然按下
                if (current_pin_state == 0) 
                { // 仍然按下
                    if (press_duration >= KEY_LONG_PRESS_TIME) 
                    {
                        key->key_short_press_count = 0;
                        key->key_long_press_count++;
                        key->key_long_press_count %= key->key_long_total_count;

                        // 发送事件到队列
                        KeyEventSendToQueue(key, KEY_EVENT_LONG_PRESS);
                        key->key_pressed = 0; 
                    }
                }
                else
                { // 已经释放
                    // 短按事件（释放时触发）
                    key->key_short_press_count++;
                    key->key_short_press_count %= key->key_short_total_count;
                    // 发送事件到队列
                    KeyEventSendToQueue(key, KEY_EVENT_SHORT_PRESS);
                    key->key_pressed = 0; // 清除标志
                }
            }
        }
        osDelay(10);
    }
}