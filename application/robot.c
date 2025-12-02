#include "robot.h"
#include "buzzer.h"
#include "led.h"
#include "key.h"
#include "servo_motor.h"
#include "board_comm.h"
#include "remote_control.h"
#include "minipc_comm.h"
#include "referee_comm.h"
#include <stdint.h>
#include "buybulletdevice.h"

static LedInstance *led;
static KeyInstance *key;
static ServoInstance *yaw_Servo;
static ServoInstance *pitch_Servo;
static BuzzerInstance *buzzer;
static Board_Control_Data_t *board_recv_data;
static MiniPC_Control_Data_t *minipc_recv_data;
static RC_ctrl_t *rc_data;
static Key_Mode_e key_mode;
static Remote_Mode_e remote_mode;
static Gimbal_Data_t gimbal;
static Bullet_t bullet;
static BulletDeviceInstance *bullet_device;


#include "cmsis_os.h"

osThreadId_t RobotTaskHandle;
const osThreadAttr_t RobotTask_attributes = {
  .name = "RobotTask",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};


void RobotInit()
{
    Led_Init_Config_s led_config={
        .type_mode=LED_B_G_R|LED_M,
        .work_mode=LED_DARK,
        .led_period={50,50,50},
        .breath_led_config = {
            .breath_direction = 1,
            .breath_duty = 0.0,
            .breath_step = 0.05,
            .breath_interval = 2,
            .breath_counter = 0,
        },
    };
    led=LedRegister(&led_config);

    static QueueHandle_t key_queue = NULL;
    key_queue = xQueueCreate(10, sizeof(Key_Event_t));
    key=KeyRegister(key_queue);

    Servo_Init_Config_s yaw_Servo_Init_Config =
    {
        .servo_pwm_config ={
            .htim = &htim1,
            .channel = TIM_CHANNEL_1,
        },
        .servo_type = SERVO_180,
        .init_angle = 90.0f,
    };
    yaw_Servo = ServoRegister(&yaw_Servo_Init_Config);
    Servo_Init_Config_s pitch_Servo_Init_Config =
    {
        .servo_pwm_config ={
            .htim = &htim1,
            .channel = TIM_CHANNEL_2,
        },
        .servo_type = SERVO_180,
        .init_angle = 90.0f,
    };
    pitch_Servo = ServoRegister(&pitch_Servo_Init_Config);

    gimbal.yaw_angle =yaw_Servo->target_angle;
    gimbal.pitch_angle =pitch_Servo->target_angle;
    Buzzer_Init_Config_s buzzer_config =
    {
        .buzzer_pwm_init_config ={
            .htim = &htim2,
            .channel = TIM_CHANNEL_1,
        },
        .loudness = 0.5,
        .work_mode = START_SONG_MODE,
    };
    buzzer = BuzzerRegister(&buzzer_config);
    remote_mode =KEY_MODE;
    key_mode = KEY_INIT_MODE;

    board_recv_data = BoardCommInit(&huart2);
    rc_data = RemoteControlInit(&huart3);
    RefereeInit(&huart1);
    bullet_device = BulletDeviceRegister();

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
    if(key->key_short_press_count==0)
    {
        LedSetMode(led, LED_DARK);
    }
    else if (key->key_short_press_count==1)
    {
        LedSetMode(led, LED_LIGHT);
    }
    else if (key->key_short_press_count==2)
    {
        LedSetMode(led, LED_BLINK|LED_BREATH);
    }
    else
    {
        LedSetMode(led, LED_FLOW|LED_BREATH);
    }
}

static void SendMode1()
{
    LedSetType(led, LED_B_G_R|LED_M);
    LedSetMode(led, LED_LIGHT);
    SetControlSendData(LED_B_G_R|LED_M,LED_LIGHT,   START_SONG_MODE,45,45);
    SendCommandData(0X01);
    // SendCommandData(0X02);
    SendCommandData(0X03);
}

static void SendMode2()
{
    LedSetType(led, LED_B_G_R|LED_M);
    LedSetMode(led, LED_BLINK|LED_BREATH);
    SetControlSendData(LED_B_G_R|LED_M,LED_LIGHT,BUZZER_OFF,45,90);
    SendCommandData(0X02);
    SendCommandData(0X03);
}

static void SendMode3()
{
    LedSetType(led, LED_B_G_R|LED_M);
    LedSetMode(led, LED_FLOW|LED_BREATH);
    SetControlSendData(LED_B_G_R|LED_M,LED_LIGHT,BUZZER_OFF,90,90);
    SendCommandData(0X03);
}

static void ControlOtherBoard()
{
    key_mode = KEY_SEND_MODE;   

    if(key->key_short_press_count==0)
    {
        SendMode1();
    }
    else if (key->key_short_press_count==1)
    {
        SendMode2();
    }
    else if (key->key_short_press_count==2)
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
        LedSetType(led, board_recv_data->led.led_type);
        LedSetMode(led, board_recv_data->led.led_mode);
        ServoMoveImmediate(yaw_Servo, (float)board_recv_data->servo.yaw_angle);
        ServoMoveImmediate(pitch_Servo, (float)board_recv_data->servo.pitch_angle);
    }
    buzzer_mode = board_recv_data->buzzer.buzzer_mode;
    if(board_recv_data->buzzer.buzzer_mode!=buzzer_mode_last)
    {
        buzzer_mode_last = buzzer_mode;
        BuzzerSetMode(buzzer, board_recv_data->buzzer.buzzer_mode);
        BuzzerResetStartSong(buzzer);
    }
}



static void ClickMouse(void)
{
    SetSendData(0, bullet.position_x, 0, bullet.position_y, 0);
    RefereeSend();

    SetSendData(0, bullet.position_x, 1, bullet.position_y, 0);
    RefereeSend();

    SetSendData(0, bullet.position_x, 0, bullet.position_y, 0);
    RefereeSend();
}

static void SetBulletNum()
{
    if(bullet_device->bullet_mode==BULLET_MODE_ADD)
    {
        bullet.need_num+=50;
        bullet_device->bullet_mode = NONE;
    }
    else if (bullet_device->bullet_mode==BULLET_MODE_SUB)
    {
        if(bullet.need_num>50)
        {
            bullet.need_num-=50;
        }
        bullet_device->bullet_mode = NONE;
    }
}


static void Select50Bullet(void)
{
    bullet.position_x=1160;
    bullet.position_y=560;
    ClickMouse();
}

static void Select100Bullet(void)
{
    bullet.position_x=1210;
    bullet.position_y=560;
    ClickMouse();
}

static void OpenBuyMenu(void)
{
    SetSendData(79, 0, 0, 0, 0);
    RefereeSend();
}

static void SelectBullet(void)
{    
    // 计算需要购买的50发和100发子弹数量
    bullet.need_100_num = bullet.need_num / 100;
    bullet.need_50_num = (bullet.need_num % 100) / 50;
    
    // 如果需要购买50发子弹
    if(bullet.need_50_num) {
        Select50Bullet();
        bullet.add_num += 50;
        bullet.need_50_num = 0;
    }
    
    // 购买所有100发子弹
    for(int i = 0; i < bullet.need_100_num; i++) {   
        Select100Bullet();
        bullet.add_num += 100;
    }
    
    // 检查是否完成购买
    if(bullet.add_num == bullet.need_num) 
    {
        bullet.add_num = 0;
        bullet.need_num = 0;
    }
}


static void ConfirmBuy(void)
{
    bullet.position_x=960;
    bullet.position_y=670;
    ClickMouse();

    bullet.position_x=860;
    bullet.position_y=560;
    ClickMouse();
    bullet_device->bullet_mode = NONE;
}

static void BuyBullet()
{
    key_mode = KEY_BUY_BULLET_MODE;
    if(bullet_device->bullet_mode==BULLET_MODE_CONFIRM)
    {
        OpenBuyMenu();
        SelectBullet();
        ConfirmBuy(); 
    }
    SetBulletNum();
    BuyBulletDeviceTask();
}

static void KeySetMode()
{
    Key_Event_t event;
    while (KeyEventReceiveFromQueue(key, &event, 0) == pdTRUE)
    {
        switch (event.type) 
        {
            case KEY_EVENT_LONG_PRESS:
                BuzzerSetMode(buzzer, LONG_SWITCH_MODE);
                BuzzerResetStartSong(buzzer);
                break;
            case KEY_EVENT_SHORT_PRESS:
                BuzzerSetMode(buzzer, SHORT_SWITCH_MODE);
                BuzzerResetStartSong(buzzer);
                break;
            default:
                break;
        }
    }
}

static void KeyProcess()
{
    key->key_long_total_count = 4;
    if (key->key_long_press_count==0)
    {
        key->key_short_total_count = 4;
        SysInit();
    }
    else if (key->key_long_press_count==1)
    {
        key->key_short_total_count =3;
        ControlOtherBoard();
    }
    else if (key->key_long_press_count==2)
    {
        BoardControl();
    }
    else if (key->key_long_press_count==3) 
    {
        BuyBullet();
    }
}

static void LimitServoAngle(Gimbal_Data_t *gimbal_data)
{
    if(gimbal_data->yaw_angle<0)
    {
        gimbal_data->yaw_angle = 0;
    } 
    else if(gimbal_data->yaw_angle>180)
    {
        gimbal_data->yaw_angle = 180;
    }

    if(gimbal_data->pitch_angle<0)
    {
        gimbal_data->pitch_angle = 0;
    } 
    else if(gimbal_data->pitch_angle>180)
    {
        gimbal_data->pitch_angle = 180;
    }
}

static void RemoteControlGimbal()
{
    gimbal.yaw_angle +=(float) 0.00001*rc_data->rc.rocker_left_x;
    gimbal.pitch_angle +=(float) 0.00001*rc_data->rc.rocker_left_y;
    LimitServoAngle(&gimbal);

    ServoMove(yaw_Servo, gimbal.yaw_angle);
    ServoMove(pitch_Servo, gimbal.pitch_angle);
    BuzzerSetMode(buzzer, BUZZER_OFF);
}


static void ControlTask()
{
    // 遥控器控制
    if(switch_is_mid(rc_data->rc.switch_right))
    {
        key_mode = KEY_INIT_MODE; 
        led->type_mode|=LED_M;
        led->work_mode|=LED_BREATH;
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
        KeySetMode();
        KeyProcess();
    }
}



void RobotTask(void *argument)
{   
    RobotInit();
    for(;;)
    {

        UsartIsOnline();
        ControlTask();
        LedTask(led);
        ServoTask();
        BuzzerTask(buzzer);
        BuyBullet();
        osDelay(1);
    }
}
