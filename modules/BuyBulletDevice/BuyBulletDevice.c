#include "cmsis_os.h"
#include <stdint.h>
#include "queue.h"
#include "BuyBulletDevice.h"
#include "referee_comm.h"


osThreadId_t           buy_bullet_TaskHandle;
const osThreadAttr_t  buy_bullet_attributes = {
  .name = "buy_bullet_Task",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};

static QueueHandle_t buy_bullet_queue;




BulletDeviceInstance *BulletDeviceRegister(QueueHandle_t queue)
{
    BulletDeviceInstance *instance = (BulletDeviceInstance *)malloc(sizeof(BulletDeviceInstance));
    memset(instance, 0, sizeof(BulletDeviceInstance));
    
    if (queue != NULL) 
    {
        instance->event_queue = queue;
    }

    buy_bullet_TaskHandle = osThreadNew(BuyBulletDeviceTask, (void*)instance, &buy_bullet_attributes);
    return instance;
}

void  SetBulletNum(BulletDeviceInstance *instance,uint8_t add_num,uint8_t sub_num)
{
    instance->need_num += add_num;
    if(instance->need_num >= sub_num)
    {
        instance->need_num -= sub_num;
    }
}

static void ClickMouse(BulletDeviceInstance *instance)
{
    SetSendData(0, instance->position_x, 0, instance->position_y, 0);
    RefereeSend();

    SetSendData(0, instance->position_x, 1, instance->position_y, 0);
    RefereeSend();

    SetSendData(0, instance->position_x, 0, instance->position_y, 0);
    RefereeSend();
}

static void Select50Bullet(BulletDeviceInstance *instance)
{
    instance->position_x=1160;
    instance->position_y=560;
    ClickMouse(instance);
}

static void Select100Bullet(BulletDeviceInstance *instance)
{
    instance->position_x=1210;
    instance->position_y=560;
    ClickMouse(instance);
}

static void OpenBuyMenu(void)
{
    SetSendData(79, 0, 0, 0, 0);
    RefereeSend();
}

static void SelectBullet(BulletDeviceInstance *instance)
{    
    // 计算需要购买的50发和100发子弹数量
    instance->need_100_num = instance->need_num / 100;
    instance->need_50_num = (instance->need_num % 100) / 50;
    
    // 如果需要购买50发子弹
    if(instance->need_50_num) {
        Select50Bullet(instance);
        instance->add_num += 50;
        instance->need_50_num = 0;
    }
    
    // 购买所有100发子弹
    for(int i = 0; i < instance->need_100_num; i++) {   
        Select100Bullet(instance);
        instance->add_num += 100;
    }
    
    // 检查是否完成购买
    if(instance->add_num == instance->need_num) 
    {
        instance->add_num = 0;
        instance->need_num = 0;
    }
}


static void ConfirmBuy(BulletDeviceInstance *instance)
{
    instance->position_x=960;
    instance->position_y=670;
    ClickMouse(instance);

    instance->position_x=860;
    instance->position_y=560;
    ClickMouse(instance);
}

static void BuyBullet(BulletDeviceInstance *instance)
{
    OpenBuyMenu();
    SelectBullet(instance);
    ConfirmBuy(instance); 
}




void BulletSendEventToQueue(BulletDeviceInstance *instance,Bullet_Event_t *event)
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
* @brief 发送设置模式事件
*/
void BulletSendBuyEvent(BulletDeviceInstance *instance, uint16_t mode)
{
    if (instance == NULL) return;
    
    Bullet_Event_t event = {
        .type = BULLET_EVENT_BUY,
        .data.mode = mode,
        .timestamp = 0
    };
    BulletSendEventToQueue(instance, &event);
}
 
/**
* @brief 发送设置类型事件
*/
void BulletSendSetNumEvent(BulletDeviceInstance *instance, uint16_t add_num,uint16_t sub_num)
{
    if (instance == NULL) return;
    
    Bullet_Event_t event = {
        .type = BULLET_EVENT_SET_NUM,
        .data.add_num = add_num,
        .data.sub_num = sub_num,
        .timestamp = 0
    };
    BulletSendEventToQueue(instance, &event);
}


/**
* @brief 发送设置类型事件
*/
void BulletSendReSetNumEvent(BulletDeviceInstance *instance)
{
    if (instance == NULL) return;
    
    Bullet_Event_t event = {
        .type = BULLET_EVENT_SET_NUM,
        .data.add_num = 0,
        .data.sub_num = 0,
        .timestamp = 0
    };
    BulletSendEventToQueue(instance, &event);
}
BaseType_t BulletReceiveEventFromQueue(BulletDeviceInstance *instance, Bullet_Event_t *event, TickType_t wait_time)
{
    if (instance->event_queue == NULL || event == NULL) {
        return pdFALSE;
    }
    
    return xQueueReceive(instance->event_queue, event, wait_time);
}


void BuyBulletDeviceTask(void * argument)
{
    BulletDeviceInstance* bullet_device =(BulletDeviceInstance*)argument;
    Bullet_Event_t event;

    for(;;)
    {
        while(BulletReceiveEventFromQueue(bullet_device,&event,0) == pdTRUE)
        {
            switch (event.type)
            {
                case BULLET_EVENT_BUY:
                    BuyBullet(bullet_device);
                    break;
                case BULLET_EVENT_SET_NUM:
                    SetBulletNum(bullet_device,event.data.add_num,event.data.sub_num);
                    break;
                default:
                break;
            }
        }
    }
}