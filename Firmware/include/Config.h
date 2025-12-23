#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ================= WiFi & Server =================
extern const char *ssid ;
extern const char *password;
extern const char *server_ip;
extern const int server_port;

// ================= I2S 音频引脚 =================
#define I2S_BCK_PIN 39
#define I2S_WS_PIN  40
#define I2S_DO_PIN  41
#define I2S_DI_PIN  42
#define I2S_PORT I2S_NUM_0
#define SAMPLE_RATE 16000

// 📸 摄像头引脚 (ESP32-S3-CAM 通用定义)
#define PWDN_GPIO_NUM     -1
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM     15
#define SIOD_GPIO_NUM     4
#define SIOC_GPIO_NUM     5
#define Y9_GPIO_NUM       16
#define Y8_GPIO_NUM       17
#define Y7_GPIO_NUM       18
#define Y6_GPIO_NUM       12
#define Y5_GPIO_NUM       10
#define Y4_GPIO_NUM       8
#define Y3_GPIO_NUM       9
#define Y2_GPIO_NUM       11
#define VSYNC_GPIO_NUM    6
#define HREF_GPIO_NUM     7
#define PCLK_GPIO_NUM     13

// ================= 交互引脚 =================
#define BUFFER_SIZE (1024 * 512) 
#define TOUCH_THRES 80000
#define LED_PIN     2 
#define RGB_PIN     48
#define TOUCH_PIN   1  
#define BUTTON_PIN  TOUCH_PIN 

// ================= I2C 总线 (OLED) =================
#define I2C_SDA         21
#define I2C_SCL         47

// ================= 🚀 新舵机配置 (直连) =================
// 删掉了 PCA9685 地址，改用直接的 GPIO 引脚
#define SERVO_PAN_PIN   14  // 水平舵机
#define SERVO_TILT_PIN  45  // 垂直舵机

// ================= 🗣️ 语音唤醒配置 =================
#define MAX_RECORD_TIME 10000    // 新增：最长录音时间（10秒防误触）
#define RECORD_TAIL_MS  600

#endif