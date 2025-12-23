#include "ServoManager.h"

void ServoManager::init() {
    // 1. 分配硬件定时器 (ESP32Servo 需要)
    ESP32PWM::allocateTimer(0);
    ESP32PWM::allocateTimer(1);
    ESP32PWM::allocateTimer(2);
    ESP32PWM::allocateTimer(3);

    // 2. 绑定引脚 (使用 Config.h 里定义的 14 和 46)
    // 500-2500 是标准脉宽，适合 SG90/MG90S
    panServo.setPeriodHertz(50);
    panServo.attach(SERVO_PAN_PIN, 500, 2500);
    
    tiltServo.setPeriodHertz(50);
    tiltServo.attach(SERVO_TILT_PIN, 500, 2500);

    isConnected = true;

    // 3. 上电归位测试
    Serial.println("Servo Init: Testing...");
    setPan(90);
    setTilt(90);
    delay(500);
    Serial.println("Servo Ready!");
}

void ServoManager::setPan(int angle) {
    if(!isConnected) return;
    // 限制角度防止堵转
    if (angle < 0) angle = 0;
    if (angle > 180) angle = 180;
    panServo.write(angle);
}

void ServoManager::setTilt(int angle) {
    if(!isConnected) return;
    if (angle < 0) angle = 0;
    if (angle > 180) angle = 180;
    tiltServo.write(angle);
}