#include "gimbal.h"
#include "servo_motor.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

osThreadId_t              gimbal_TaskHandle;
const osThreadAttr_t gimbal_Task_attributes = {
  .name = "servo_Task",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};

static GimbalInstance *gimbal_instance;
GimbalInstance *GimbalRegister(QueueHandle_t queue)
{
    GimbalInstance *_instance = (GimbalInstance *)malloc(sizeof(GimbalInstance));
    memset(_instance, 0, sizeof(GimbalInstance));

    _instance->servo[YAW_ID]   = ServoRegister();
    _instance->servo[PITCH_ID] = ServoRegister();

    if (queue != NULL) 
    {
        _instance->event_queue = queue;
    }

    gimbal_TaskHandle = osThreadNew(GimbalTask, (void*)gimbal_instance, &gimbal_Task_attributes);

    gimbal_instance =_instance;

    return _instance;
}


/************************队列操作函数************************/

/**
* @brief 发送Gimbal事件到队列
*/

void GimbalSendEventToQueue(GimbalInstance *instance, Gimbal_Event_t *event)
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
* @brief 从队列接收Gimbal事件
*/
BaseType_t GimbalReceiveEventFromQueue(GimbalInstance *instance, Gimbal_Event_t *event, TickType_t wait_time)
{
	if (instance == NULL || instance->event_queue == NULL || event == NULL) {
		return pdFALSE;
	}

	return xQueueReceive(instance->event_queue, event, wait_time);
}

/**
* @brief 发送运动事件
*/
void GimbalSendMoveAngleEvent(GimbalInstance *instance, uint8_t yaw_angle,uint8_t pitch_angle)
{
    if (instance == NULL) return;
    Gimbal_Event_t event = {
        .type = GIMBAL_EVENT_MOVE_ANGLE,
        .data.yaw_angle = yaw_angle,
        .data.pitch_angle = pitch_angle,
        .timestamp = 0
    };
	GimbalSendEventToQueue(instance, &event);
}
 
/**
* @brief 发送停止事件
*/
void GimbalSendStopEvent(GimbalInstance *instance, uint8_t angle[2])
{
    if (instance == NULL) return;
    
    Gimbal_Event_t event = {
        .type = GIMBAL_EVENT_STOP,
        .timestamp = 0
    };
    
    GimbalSendEventToQueue(instance, &event);
}


void GimbalTask(void *argument)
{
  GimbalInstance *gimbal = (GimbalInstance*)argument;
  Gimbal_Event_t event;

  for (;;) 
  {
      // 处理队列事件（非阻塞）
      while (GimbalReceiveEventFromQueue(gimbal, &event, 0) == pdTRUE) 
      {
        switch (event.type) 
        {
            case GIMBAL_EVENT_MOVE_ANGLE:
                ServoMove(gimbal->servo[YAW_ID], event.data.yaw_angle);
                ServoMove(gimbal->servo[PITCH_ID], event.data.pitch_angle);
                break;
            case GIMBAL_EVENT_STOP:
                ServoStop(gimbal->servo[YAW_ID]);
                ServoStop(gimbal->servo[PITCH_ID]);
                break;
            default:
                break;
        }
      }
      osDelay(20);
  }
}