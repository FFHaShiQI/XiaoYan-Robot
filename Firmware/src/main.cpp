#include <Arduino.h>
#include "Config.h"
#include "CameraManager.h"
#include "FaceManager.h"
#include "AudioManager.h"
#include "NetworkManager.h"
#include "ServoManager.h"
#include <Wire.h>

// === 实例化各部门 ===
CameraManager camera;
FaceManager face;
AudioManager audio;
NetworkManager net;
ServoManager servo;
int totalAudioReceived = 0;
// === 全局状态 ===
RobotState currentState = STATE_IDLE;
unsigned long lastAudioTime = 0;
bool isRecording = false;
unsigned long recordStartTime = 0;

// === 触摸相关变量 ===
bool touchPressed = false;       // 去抖后的最终状态
bool lastRawState = false;       // 上一次的原始读取状态
unsigned long lastDebounceTime = 0; 
const int TOUCH_DEBOUNCE = 50;   // 去抖时间 50ms

// === 触摸检测函数 ===
bool isTouchPressed() {
    // 读取触摸值（值越小表示触摸越强）
    int touchValue = touchRead(TOUCH_PIN);
    //Serial.printf("Touch Value: %d\n", touchValue); // 调试用
    return (touchValue > TOUCH_THRES);
}

// === WebSocket 回调处理业务逻辑 ===
void onWebSocketEvent(WStype_t type, uint8_t * payload, size_t length) {
    switch(type) {
        case WStype_DISCONNECTED: Serial.println("[WS] Disconnected!"); break;
        case WStype_CONNECTED:    Serial.println("[WS] Connected!"); currentState = STATE_IDLE; break;
        case WStype_TEXT:
            // --- 舵机指令 ---
            Serial.printf("[WS] Received Text: %s\n", payload);
            if (strncmp((char*)payload, "CMD:PAN:", 8) == 0) {
                int angle = atoi((char*)payload + 8);
                Serial.printf("Execute PAN: %d\n", angle); // 🔴【新增】打印解析角度
                servo.setPan(angle);
            }
            else if (strncmp((char*)payload, "CMD:TILT:", 9) == 0) {
                int angle = atoi((char*)payload + 9);
                Serial.printf("Execute TILT: %d\n", angle); // 🔴【新增】打印解析角度
                servo.setTilt(angle);
            }
            // --- 视觉指令 ---
            else if (strncmp((char*)payload, "CMD:CAPTURE", length) == 0) {
                // 1. 闪光灯提示
                // face.flash(); // 可以后续加个 flash 方法
                Serial.println("Execute CAPTURE");
                // 2. 拍照
                camera_fb_t* fb = camera.capture();
                if (fb) {
                    net.sendImage(fb->buf, fb->len);
                    camera.free(fb);
                    Serial.println("Image Sent!");
                }
            }
            // --- LED 指令 ---
            else if (strncmp((char*)payload, "CMD:LED_ON", length) == 0) digitalWrite(LED_PIN, HIGH);
            else if (strncmp((char*)payload, "CMD:LED_OFF", length) == 0) digitalWrite(LED_PIN, LOW);
            break;
            
        case WStype_BIN:
            totalAudioReceived += length;
    Serial.printf("[Audio] 收到 %d bytes, 累计 %d bytes\n", length, totalAudioReceived);
    audio.pushAudio(payload, length);
    currentState = STATE_SPEAKING;
    lastAudioTime = millis();
    break;
    }
}

void setup() {
    Serial.begin(115200);
    Wire.begin(I2C_SDA, I2C_SCL);
    pinMode(LED_PIN, OUTPUT);

    camera.init();
    face.init();
    audio.init();
    servo.init();
    net.init();
    net.webSocket.onEvent(onWebSocketEvent);
    
    Serial.println("System Ready!");
    Serial.println("模式：按住 G1 录音，松开 G1 发送");
}

void loop() {
    net.loop(); 

    // 1. 自动复位
    if (currentState == STATE_SPEAKING) {
        if (!audio.isPlaying() && (millis() - lastAudioTime > 500)) {
            currentState = STATE_IDLE;
            audio.clearBuffer();
        }
    }
    
    // 2. 更新表情
    face.update(currentState);

    // ==========================================
    // 🔴 核心修改 2：按住录音逻辑 (保持不变)
    // ==========================================

    bool reading = isTouchPressed(); // 读取当前状态(现在逻辑正确了)
    unsigned long now = millis();

    // 防抖计时
    if (reading != lastRawState) {
        lastDebounceTime = now;
    }
    lastRawState = reading;

    // 状态确认
    if ((now - lastDebounceTime) > TOUCH_DEBOUNCE) {
        if (reading != touchPressed) {
            touchPressed = reading;

            // --- 按下瞬间 (IDLE -> RECORDING) ---
            if (touchPressed && (currentState == STATE_IDLE || currentState == STATE_THINKING)) {
                Serial.println(">>> 触摸按下：开始录音");
                currentState = STATE_RECORDING;
                isRecording = true;
                recordStartTime = now;
                audio.clearBuffer();
                net.sendText("START");
                digitalWrite(LED_PIN, HIGH);
            }
            
            // --- 松开瞬间 (RECORDING -> THINKING) ---
            else if (!touchPressed && currentState == STATE_RECORDING) {
                Serial.println("<<< 触摸释放：结束录音");
                isRecording = false;
                currentState = STATE_THINKING;
                net.sendText("END");
                digitalWrite(LED_PIN, LOW);
            }
        }
    }

    // --- 录音执行中 ---
    if (currentState == STATE_RECORDING && isRecording) {
        int16_t recordBuf[512];
        size_t bytesRead = audio.record(recordBuf, sizeof(recordBuf));
        if (bytesRead > 0) {
            net.sendAudio((uint8_t*)recordBuf, bytesRead);
        }

        // 超时保护
        if (now - recordStartTime > MAX_RECORD_TIME) {
            Serial.println("!!! 超时停止");
            isRecording = false;
            currentState = STATE_THINKING;
            net.sendText("END");
            digitalWrite(LED_PIN, LOW);
        }
    }
}