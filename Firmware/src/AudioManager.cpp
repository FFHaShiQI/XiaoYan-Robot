#include "AudioManager.h"
#include "Config.h"

void AudioManager::init() {
    // 1. 配置 I2S
    i2s_config_t i2s_config = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX | I2S_MODE_RX),
        .sample_rate = SAMPLE_RATE,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
        .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count = 16,   // 加大缓冲区
        .dma_buf_len = 512,   // 加大缓冲区
        .use_apll = false, 
        .tx_desc_auto_clear = true, 
        .fixed_mclk = 0
    };
    
    i2s_pin_config_t pin_config = { 
        .bck_io_num = I2S_BCK_PIN, 
        .ws_io_num = I2S_WS_PIN, 
        .data_out_num = I2S_DO_PIN, 
        .data_in_num = I2S_DI_PIN 
    };

    i2s_driver_install(I2S_PORT, &i2s_config, 0, NULL);
    i2s_set_pin(I2S_PORT, &pin_config);
    i2s_zero_dma_buffer(I2S_PORT);

    // 2. 创建 RingBuffer
    audioBuffer = xRingbufferCreate(BUFFER_SIZE, RINGBUF_TYPE_BYTEBUF);

    // 3. 启动播放线程 (优先级设高一点)
    xTaskCreatePinnedToCore(playTaskTrampoline, "AudioPlay", 4096, this, 5, &playTaskHandle, 1);
}

void AudioManager::playTaskTrampoline(void *arg) {
    ((AudioManager*)arg)->playTask();
}

void AudioManager::playTask() {
    size_t bytes_written;
    while (true) {
        size_t size = 0;
        // 从 RingBuffer 取数据，等待时间 5ms
        void *data = xRingbufferReceive(audioBuffer, &size, 5 / portTICK_PERIOD_MS);
        
        if (data != NULL) {
            // 写入 I2S 播放
            i2s_write(I2S_PORT, data, size, &bytes_written, portMAX_DELAY);
            vRingbufferReturnItem(audioBuffer, data);
        }
    }
}

void AudioManager::pushAudio(uint8_t* data, size_t length) {
    // 简单的音量处理：为了防止爆音，这里也可以做除法
    int16_t* pcm = (int16_t*)data;
    for (int i=0; i < length/2; i++) {
        pcm[i] = pcm[i] / 2; // 音量减半
    }
    // 等待 100ms，给点时间消化
    xRingbufferSend(audioBuffer, data, length, 100 / portTICK_PERIOD_MS);
}

size_t AudioManager::record(int16_t* buffer, size_t bufferSize) {
    size_t bytes_read = 0;
    i2s_read(I2S_PORT, buffer, bufferSize, &bytes_read, 0); // 非阻塞读取
    return bytes_read;
}

// 彻底清空缓冲区的逻辑
void AudioManager::clearBuffer() {
    // 1. 先清空 I2S 硬件缓存 (这只是当前那一帧)
    i2s_zero_dma_buffer(I2S_PORT);

    // 2. 暴力清空 RingBuffer (这才是关键！把排队的数据全读出来打掉)
    size_t size;
    void *item;
    // 只要能读到数据，就一直读，直到读空为止
    while ((item = xRingbufferReceive(audioBuffer, &size, 0)) != NULL) {
        vRingbufferReturnItem(audioBuffer, item);
    }
}

bool AudioManager::isPlaying() {
    // 简单判断：检查 RingBuffer 是否为空
    UBaseType_t itemsWaiting;
    vRingbufferGetInfo(audioBuffer, NULL, NULL, NULL, NULL, &itemsWaiting);
    return itemsWaiting > 0;
}

// 计算当前音量 (均方根 RMS 的简化版)
float AudioManager::getVolume() {
    int16_t tempBuffer[256];
    size_t bytesRead = 0;
    
    // 尝试读取一小段音频 (非阻塞)
    // 注意：这里读取会消耗掉一点点数据，但在 IDLE 状态下没关系
    i2s_read(I2S_PORT, tempBuffer, sizeof(tempBuffer), &bytesRead, 0);
    
    if (bytesRead == 0) return 0;

    long sum = 0;
    int samples = bytesRead / 2;
    for (int i = 0; i < samples; i++) {
        // 取绝对值累加，简单粗暴但有效
        sum += abs(tempBuffer[i]);
    }
    
    return (float)(sum / samples);
}