#include "buzzer.h"
#include "bsp_pwm.h"
#include "stdlib.h"
#include "string.h"
#include "tim.h"
#include <stdint.h>

static BuzzerInstance *buzzer;

static Buzzer_Init_Config_s buzzer_config = {
    .buzzer_pwm_init_config = {
      .htim = &htim2,
      .channel = TIM_CHANNEL_1,
    },
};

// 启动音
const Note_t start_song[] = {
    {523.25, 300},  
    {587.33, 200},  
    {783.99, 500},  
};

// 瞄准提示音
const Note_t aim_song[] = {
    {1000, 100}
};

// 警报音1
const Note_t Warning1_song[] = {
    {1000, 200},
    {0, 200},
};

const Note_t Warning2_song[] = {
    {1000, 200},
    {0, 400},
};

const Note_t Warning3_song[] = {
    {1000, 200},
    {0, 600},
};

//短按切换音
const Note_t short_switch_song[] = {
    {1000, 100},
};

const Note_t long_switch_song[] = {
    {1000, 100},
    {0, 100},
    {1000, 100},
};
BuzzerInstance *BuzzerRegister(Buzzer_Init_Config_s *config)
{
    BuzzerInstance *instance = (BuzzerInstance *)malloc(sizeof(BuzzerInstance));
    memset(instance, 0, sizeof(BuzzerInstance));
    
    instance->buzzer_pwm = PWMRegister(&buzzer_config.buzzer_pwm_init_config);
    
    instance->frequency = config->frequency;
    instance->work_mode = config->work_mode;
    instance->loudness = config->loudness;

    
    // BuzzerSetMode(instance, config->work_mode);

    buzzer = instance;
    return instance;
}

//将原来初始化的活放到这个函数中
void BuzzerSetMode(BuzzerInstance *_instance, Buzzer_Work_Mode_e mode)
{
    if (_instance == NULL) return;

    if (_instance->work_mode == mode && _instance->last_work_mode == mode) 
    {
        return;
    }

    _instance->work_mode = mode;
    _instance->song.init_flag = 0;  // 重置初始化标志
    _instance->song.current_note = 0;
    _instance->last_work_mode= mode;

    // 根据模式设置对应的歌曲和播放模式
    switch (mode)
    {
        case START_SONG_MODE:
            _instance->song.song = start_song;
            _instance->song.note_count = sizeof(start_song) / sizeof(Note_t);
            _instance->song.play_mode = PLAY_ONCE;
            break;
            
        case AIM_MODE:
            _instance->song.song = aim_song;
            _instance->song.note_count = sizeof(aim_song) / sizeof(Note_t);
            _instance->song.play_mode = PLAY_LOOP;  // 改为循环播放
            break;
            
        case WARNING1_MODE:
            _instance->song.song = Warning1_song;
            _instance->song.note_count = sizeof(Warning1_song) / sizeof(Note_t);
            _instance->song.play_mode = PLAY_LOOP;
            break;
        case WARNING2_MODE:
            _instance->song.song = Warning2_song;
            _instance->song.note_count = sizeof(Warning2_song) / sizeof(Note_t);
            _instance->song.play_mode = PLAY_LOOP;
            break;
        case LONG_SWITCH_MODE:
            _instance->song.song = long_switch_song;
            _instance->song.note_count = sizeof(long_switch_song) / sizeof(Note_t);
            _instance->song.play_mode = PLAY_ONCE;
            break;
        case SHORT_SWITCH_MODE:
            _instance->song.song = short_switch_song;
            _instance->song.note_count = sizeof(short_switch_song) / sizeof(Note_t);
            _instance->song.play_mode = PLAY_ONCE;
            break;
        case BUZZER_OFF:
        default:
            PWMStop(_instance->buzzer_pwm);
            _instance->song.song = NULL;
            _instance->song.note_count = 0;
            break;
    }
}

static void BuzzerSetFrequency(BuzzerInstance * _instance, uint32_t freq)
{   
    _instance->frequency = freq;
    
    if (freq == 0) 
    {
        PWMStop(_instance->buzzer_pwm);
        return;
    }
    
    PWMStart(_instance->buzzer_pwm);
    
    // 计算周期：周期 = 1 / 频率
    float period = 1.0f / freq;
    PWMSetPeriod(_instance->buzzer_pwm, period);
    
    // 重新设置占空比
    PWMSetDutyRatio(_instance->buzzer_pwm, _instance->loudness);
}

void BuzzerSetLoudness(BuzzerInstance * _instance, float loudness)
{   
    _instance->loudness = loudness;
}

//重置启动音，以便可以再次播放
void BuzzerResetStartSong(BuzzerInstance *_instance)
{
    if (_instance == NULL) return;
    
    if (_instance->song.play_mode == PLAY_ONCE) {
        _instance->song.init_flag = 0;
        _instance->song.current_note = 0;
        _instance->song.finished=0;
    }
}

/* 开始播放指定音符 */
static void SongStartNote(BuzzerInstance *_instance, uint16_t note_index)
{
    const Note_t *note = &_instance->song.song[note_index];
    _instance->song.note_start_time = HAL_GetTick();
    BuzzerSetFrequency(_instance, (uint32_t)note->freq);
}

static void SongNextNote(BuzzerInstance *_instance)
{
    _instance->song.current_note++;
    
    // 检查是否到达歌曲末尾
    if (_instance->song.current_note >= _instance->song.note_count) 
    {
        if (_instance->song.play_mode == PLAY_LOOP) 
        {
            // 循环播放：回到第一个音符
            _instance->song.current_note = 0;
            SongStartNote(_instance, 0);
        }
        else 
        {
            // 播放一次：停止播放并关闭蜂鸣器
            _instance->work_mode = BUZZER_OFF;
            _instance->song.init_flag = 0;
            PWMStop(_instance->buzzer_pwm);
            _instance->song.finished=1;
        }
    }
    else 
    {
        // 播放下一个音符
        SongStartNote(_instance, _instance->song.current_note);
    }
}

/* 开始播放歌曲 */
static void BuzzerPlaySong(BuzzerInstance *_instance)
{
    if (_instance->song.song == NULL || _instance->song.note_count == 0||_instance->song.finished==1) return;
    
    if (_instance->song.init_flag == 0)
    {
        _instance->song.current_note = 0;
        _instance->song.init_flag = 1;        
        // 开始播放第一个音符
        SongStartNote(_instance, 0);
    }
}

void SetBuzzerPlayMode(BuzzerInstance *_instance, Play_Mode_e mode)
{
    _instance->song.play_mode = mode;
}

void BuzzerTask(BuzzerInstance *_instance)
{
    if (_instance == NULL) return;
    
    // 如果暂停或关闭模式，直接返回
    if (_instance->work_mode == BUZZER_OFF) {
        return;
    }
    
    // 歌曲模式处理
    if (_instance->work_mode >= START_SONG_MODE && _instance->work_mode <= LONG_SWITCH_MODE)
    {
        if (_instance->song.play_mode == PLAY_LOOP) 
        {
            _instance->song.finished=0;
        }
        // 先初始化歌曲播放
        BuzzerPlaySong(_instance);
        
        // 检查当前音符是否播放完成
        if (_instance->song.init_flag == 1 && _instance->song.current_note < _instance->song.note_count)
        {
            uint32_t current_time = HAL_GetTick();
            const Note_t *current_note = &_instance->song.song[_instance->song.current_note];
            uint32_t elapsed_time = current_time - _instance->song.note_start_time;
            
            if (elapsed_time >= current_note->duration) 
            {
                SongNextNote(_instance);
            }
        }
    }
}