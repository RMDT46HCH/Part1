#include "robot.h"
#include "BuyBulletDevice.h"
#include "buzzer.h"
#include "led.h"
#include "key.h"
#include "servo_motor.h"
#include "board_comm.h"
#include "remote_control.h"
#include "minipc_comm.h"
#include "referee_comm.h"
#include <stdint.h>
#include "gimbal.h"
static LedInstance *led;
static KeyManager *key_manager;

static BuzzerInstance *buzzer;
static Board_Control_Data_t *board_recv_data;
static MiniPC_Control_Data_t *minipc_recv_data;
static RC_ctrl_t *rc_data;
static Key_Mode_e key_mode;
static Remote_Mode_e remote_mode;
static GimbalInstance *gimbal;
static Gimbal_Data_t gimbal_data;
// static Bullet_t bullet;
static BulletDeviceInstance *bullet_device;

#include "cmsis_os.h"
#include "queue.h"

osThreadId_t RobotTaskHandle;
const osThreadAttr_t RobotTask_attributes = {
  .name = "RobotTask",
  .stack_size = 1024  * 4,
  .priority = (osPriority_t) osPriorityNormal,
};


void RobotInit()
{
    static QueueHandle_t led_queue = NULL;
    led_queue = xQueueCreate(10, sizeof(Led_Event_t));
    led = LedRegister(led_queue);

    static QueueHandle_t key_queue = NULL;
    key_queue = xQueueCreate(10, sizeof(Key_Event_t));
    key_manager = KeyManagerInit(key_queue);

    static QueueHandle_t buzzer_queue = NULL;
    buzzer_queue = xQueueCreate(10, sizeof(Buzzer_Event_t));
    buzzer = BuzzerRegister(buzzer_queue);
    BuzzerSendWorkModeEvent(buzzer, START_SONG_MODE);

    static QueueHandle_t gimbal_queue = NULL;
    gimbal_queue = xQueueCreate(10, sizeof(Gimbal_Event_t));
    gimbal = GimbalRegister(gimbal_queue);

    static QueueHandle_t bullet_device_queue = NULL;
    bullet_device_queue = xQueueCreate(10, sizeof(Bullet_Event_t));
    bullet_device = BulletDeviceRegister(bullet_device_queue);

    remote_mode =   KEY_MODE;
    key_mode = KEY_INIT_MODE;

    RefereeInit(&huart1);
    board_recv_data = BoardCommInit(&huart2);
    rc_data = RemoteControlInit(&huart3);
    RobotTaskHandle = osThreadNew(RobotTask, NULL, &RobotTask_attributes);
}

static void UsartIsOnline()
{
    // if (!BoardCommIsOnline()&&key_mode==KEY_RECEIVE_MODE) 
    // {
    //     LedSetType(led, LED_R);
    //     LedSetMode(led,LED_BLINK);
    //     BuzzerSetMode(buzzer, WARNING1_MODE);
    // }

    // if (!RemoteControlIsOnline()&&remote_mode!=KEY_MODE) 
    // {
    //     LedSetType(led, LED_B_G_R);
    // }
}

static void SysInit()
{
    key_mode = KEY_INIT_MODE;   
    if(key_manager->key[SWITCH_ID]->key_short_press_count==0)
    {
        LedSendModeEvent(led, LED_DARK);
        
    }
    else if (key_manager->key[SWITCH_ID]->key_short_press_count==1)
    {
        LedSendModeEvent(led, LED_LIGHT);
    }
    else
    {
        LedSendModeEvent(led, LED_FLOW);
    }
}

static void SendMode1()
{
    LedSendTypeEvent(led, LED_B|LED_G|LED_R|LED_M);
    LedSendModeEvent(led, LED_LIGHT);

    SetControlSendData(LED_B|LED_G|LED_R|LED_M,LED_LIGHT,   START_SONG_MODE,45,45);
    SendCommandData(0X01);
    // SendCommandData(0X02);
    SendCommandData(0X03);
}

static void SendMode2()
{
    LedSendTypeEvent(led, LED_B|LED_G|LED_R|LED_M);
    LedSendModeEvent(led, LED_DARK);

    SetControlSendData(LED_B|LED_G|LED_R|LED_M,LED_LIGHT,BUZZER_OFF,45,90);
    SendCommandData(0X02);
    SendCommandData(0X03);
}

static void SendMode3()
{
    LedSendTypeEvent(led, LED_B|LED_G|LED_R|LED_M);
    LedSendModeEvent(led, LED_FLOW);
    SetControlSendData(LED_B|LED_G|LED_R|LED_M,LED_LIGHT,BUZZER_OFF,90,90);
    SendCommandData(0X03);
}

static void ControlOtherBoard()
{
    key_mode = KEY_SEND_MODE;   

    if(key_manager->key[SWITCH_ID]->key_short_press_count==0)
    {
        SendMode1();
    }
    else if (key_manager->key[SWITCH_ID]->key_short_press_count==1)
    {
        SendMode2();
    }
    else if (key_manager->key[SWITCH_ID]->key_short_press_count==2)
    {
        SendMode3();
    }
}

static uint8_t buzzer_mode;
static uint8_t buzzer_mode_last;

static void BoardControl()
{
    key_mode = KEY_RECEIVE_MODE;
    if(board_recv_data->header == BOARD_HEADER)
    {
        LedSendTypeEvent(led, board_recv_data->led.led_type);
        LedSendModeEvent(led, board_recv_data->led.led_mode);
        // ServoMoveImmediate(yaw_Servo, (float)board_recv_data->servo.yaw_angle);
        // ServoMoveImmediate(pitch_Servo, (float)board_recv_data->servo.pitch_angle);
    }
    buzzer_mode = board_recv_data->buzzer.buzzer_mode;
    if(board_recv_data->buzzer.buzzer_mode!=buzzer_mode_last)
    {
        buzzer_mode_last = buzzer_mode;
        BuzzerSetMode(buzzer, board_recv_data->buzzer.buzzer_mode);
        BuzzerRestartSong(buzzer);
    }
}





static void BuyBullet()
{

    Key_Event_t event;
    while (KeyEventReceiveFromQueue( &event, 0) == pdTRUE)
    {
        if(ADD_ID == event.data.id)
        {
            switch (event.type) 
            {
                case KEY_EVENT_LONG_PRESS:
                case KEY_EVENT_SHORT_PRESS:
                BulletSendSetNumEvent(bullet_device, 50,0);
                BulletSendReSetNumEvent(bullet_device);
                    break;
                default:
                    break;
            }
        }
        if(SUB_ID == event.data.id)
        {
            switch (event.type) 
            {
                case KEY_EVENT_LONG_PRESS:
                case KEY_EVENT_SHORT_PRESS:
                BulletSendSetNumEvent(bullet_device, 0,50);
                    break;
                default:
                    break;
            }
        }
        if(CONFIRM_ID == event.data.id)
        {
            switch (event.type) 
            {
                case KEY_EVENT_LONG_PRESS:
                case KEY_EVENT_SHORT_PRESS:
                BulletSendBuyEvent(bullet_device,BULLET_MODE_CONFIRM);
                    break;
                default:
                    break;
            }
        }

    }
}

static void SetMode()
{
    Key_Event_t event;
    while (KeyEventReceiveFromQueue(&event, 0) == pdTRUE)
    {
        if(event.data.id==SWITCH_ID)
        {
            switch (event.type) 
            {
                case KEY_EVENT_LONG_PRESS:
                    BuzzerSendWorkModeEvent(buzzer,LONG_SWITCH_MODE);
                    BuzzerSendRestartEvent(buzzer);
                    break;
                case KEY_EVENT_SHORT_PRESS:
                    BuzzerSendWorkModeEvent(buzzer,SHORT_SWITCH_MODE);
                    BuzzerSendRestartEvent(buzzer);
                    break;
                default:
                    break;
            }
        }
    }
}

static void ModeProcess()
{
    key_manager->key[SWITCH_ID]->key_long_total_count = 4;
    if (key_manager->key[SWITCH_ID]->key_long_press_count==0)
    {
        key_manager->key[SWITCH_ID]->key_short_total_count = 4;
        SysInit();
    }
    else if (key_manager->key[SWITCH_ID]->key_long_press_count==1)
    {
        key_manager->key[SWITCH_ID]->key_short_total_count =3;
        ControlOtherBoard();
    }
    else if (key_manager->key[SWITCH_ID]->key_long_press_count==2)
    {
        BoardControl();
    }
    else if (key_manager->key[SWITCH_ID]->key_long_press_count==3) 
    {
        BuyBullet();
    }
}

static void LimitServoAngle(Gimbal_Data_t *gimbal_data)
{
    if(gimbal_data->angle[0]<0)
    {
        gimbal_data->angle[0] = 0;
    } 
    else if(gimbal_data->angle[0]>180)
    {
        gimbal_data->angle[0] = 180;
    }

    if(gimbal_data->angle[1]<0)
    {
        gimbal_data->angle[1] = 0;
    } 
    else if(gimbal_data->angle[1]>180)
    {
        gimbal_data->angle[1] = 180;
    }
}

static void RemoteControlGimbal()
{
    GimbalSendMoveAngleEvent(gimbal, &gimbal_data.angle[2]);
    gimbal_data.angle[YAW_ID] +=(float) 0.00001*rc_data->rc.rocker_left_x;
    gimbal_data.angle[PITCH_ID] +=(float) 0.00001*rc_data->rc.rocker_left_y;
    LimitServoAngle(&gimbal);
}


static void ControlTask()
{
    // 遥控器控制
    if(switch_is_mid(rc_data->rc.switch_right))
    {
        key_mode = KEY_INIT_MODE; 
        led->type_mode|=LED_M;
        if(switch_is_down(rc_data->rc.switch_left))
        {
            remote_mode = REMOTE_GIMBAL_MODE;
            RemoteControlGimbal();
        }
        else
        {
            remote_mode = REMOTE_BUY_MODE;
            BuyBullet();
        }
    }
    // 第二优先级：按键控制（遥控器左右开关都拨到下/未连接遥控器时启用）
    else if (switch_is_down(rc_data->rc.switch_right) || rc_data->rc.switch_right == NULL)
    {
        SetMode();
        ModeProcess();
    }
}



void RobotTask(void *argument)
{   
    for(;;)
    {
        // UsartIsOnline();
        ControlTask();
        // ServoTask();
        // BuzzerTask(buzzer);
        // BuyBullet();
        osDelay(1);
    }
}
