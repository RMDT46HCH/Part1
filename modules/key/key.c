#include "key.h"
#include <stdint.h>
#include <stdlib.h>
#include "bsp_gpio.h"
#include "string.h"
#include "cmsis_os.h"
#include "queue.h"

// 默认配置
Key_Init_Config_s config[4] = {
//switch
{
        .key_init_config = {
        .GPIOx = GPIOA,
        .GPIO_Pin = GPIO_PIN_4,
        .exti_mode = GPIO_EXTI_MODE_FALLING,
        },
        .id = SWITCH_ID
    },
//add
{
        .key_init_config = 
        {
            .GPIO_Pin = GPIO_PIN_1,
            .GPIOx = GPIOB,
        },
        .id = ADD_ID
    },
//sub
{
        .key_init_config = 
        {
        .GPIO_Pin = GPIO_PIN_2,
        .GPIOx = GPIOB,
        },
        .id = SUB_ID
    },
//confirm
{   
        .key_init_config = 
        {
            .GPIO_Pin = GPIO_PIN_3,
            .GPIOx = GPIOB,
        },
        .id = CONFIRM_ID
    }
};

static KeyManager *key_manager;

osThreadId_t              key_TaskHandle;
const osThreadAttr_t key_Task_attributes = {
  .name = "key_Task",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};

static QueueHandle_t key_queue;

/************************按键处理************************/
static void RecordSwitchPress(GPIOInstance *gpio)
{
    if (key_manager != NULL) {
        key_manager->key[SWITCH_ID]->key_pressed = 1;
        key_manager->key[SWITCH_ID]->key_press_time = HAL_GetTick();
    }
}

static void RecordAddPress(GPIOInstance *gpio)
{
    if (key_manager->key != NULL) {
        key_manager->key[ADD_ID]->key_pressed = 1;
        key_manager->key[ADD_ID]->key_press_time = HAL_GetTick();
    }
}

static void RecordSubPress(GPIOInstance *gpio)
{
    if (key_manager->key != NULL) {
        key_manager->key[SUB_ID]->key_pressed = 1;
        key_manager->key[SUB_ID]->key_press_time = HAL_GetTick();
    }
}

static void RecordConfirmPress(GPIOInstance *gpio)
{
    if (key_manager->key != NULL) {
        key_manager->key[CONFIRM_ID]->key_pressed = 1;
        key_manager->key[CONFIRM_ID]->key_press_time = HAL_GetTick();
    }
}

/************************按键注册************************/
KeyInstance *KeyRegister(uint8_t id)
{
    KeyInstance *instance = (KeyInstance *)malloc(sizeof(KeyInstance));
    if (instance == NULL) {
        return NULL;
    }
    memset(instance, 0, sizeof(KeyInstance));

    instance->key_gpio = GPIORegister(&config[id].key_init_config);
    instance->id =id;

    if (instance->id == SWITCH_ID) 
    {
        instance->key_gpio->gpio_callback = RecordSwitchPress;
    }
    else if (instance->id == ADD_ID) 
    {
        instance->key_gpio->gpio_callback = RecordAddPress;
    }
    else if (instance->id == SUB_ID) 
    {
        instance->key_gpio->gpio_callback = RecordSubPress;
    }
    else if (instance->id == CONFIRM_ID) 
    {
        instance->key_gpio->gpio_callback = RecordConfirmPress;
    }
    key_manager->key[id] = instance;
    return instance;
}

KeyManager *KeyManagerInit(QueueHandle_t queue)
{
    KeyManager *manager = (KeyManager *)malloc(sizeof(KeyManager));
    manager->key[SWITCH_ID]=KeyRegister(SWITCH_ID);
    manager->key[ADD_ID]=KeyRegister(ADD_ID);
    manager->key[SUB_ID]=KeyRegister(SUB_ID);
    manager->key[CONFIRM_ID]=KeyRegister(CONFIRM_ID);

    key_manager->idx_max = KEY_MAX_ID;
    if(queue == NULL)
    {
        key_queue = queue;
    }
    
    key_TaskHandle = osThreadNew(KeyTask, (void*)key_manager, &key_Task_attributes);

    key_manager = manager;

    return manager;
}
/**
* @brief 发送按键事件到队列
*/
void KeyEventSendToQueue(KeyInstance *key, key_event_type_e event_type)
{
    if (key_manager == NULL || key_manager->event_queue == NULL || key == NULL) {
        return;
    }

    Key_Event_t event = 
    {
        .type = event_type,
        .timestamp = HAL_GetTick(),
        .data.press_count = (event_type == KEY_EVENT_SHORT_PRESS) ? 
                            key->key_short_press_count : key->key_long_press_count,
        .data.id = key->id,
    };

    // 发送到队列
    xQueueSend(key_manager->event_queue, &event, 0);
}

/**
 * @brief 从队列接收按键事件
 */
 BaseType_t KeyEventReceiveFromQueue( Key_Event_t *event, TickType_t wait_time)
 {
     if (key_manager->event_queue == NULL || event == NULL) {
         return pdFALSE;
     }
     
     return xQueueReceive(key_manager->event_queue, event, wait_time);
 }


 

void KeyTask(void *argument)
{
    KeyManager *key_manage = (KeyManager *)argument;
    for (;;) 
    {
        for (uint8_t i = 0; i < key_manage->idx_max; i++)
        {
           KeyInstance *key = key_manager->key[i];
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
        }
        osDelay(10);
    }
}