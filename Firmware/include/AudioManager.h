#ifndef AUDIO_MANAGER_H
#define AUDIO_MANAGER_H

#include <Arduino.h>
#include <driver/i2s.h>
#include <freertos/ringbuf.h>
#include "Config.h"

class AudioManager {
private:
    RingbufHandle_t audioBuffer;
    // 音频播放任务句柄
    TaskHandle_t playTaskHandle; 

    // 内部静态函数，作为 FreeRTOS 任务入口
    static void playTaskTrampoline(void *arg);
    void playTask(); // 实际的任务逻辑

public:
    void init();
    
    // 把接收到的音频数据塞入缓冲区 (非阻塞)
    void pushAudio(uint8_t* data, size_t length);
    
    // 尝试读取麦克风数据 (返回读取字节数)
    size_t record(int16_t* buffer, size_t bufferSize);
    
    // 清空缓冲区 (比如开始说话前)
    void clearBuffer();
    
    // 检查是否正在播放 (用于状态判断)
    bool isPlaying();

    float getVolume();
};

#endif