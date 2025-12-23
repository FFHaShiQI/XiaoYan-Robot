#ifndef SERVO_MANAGER_H
#define SERVO_MANAGER_H

#include <ESP32Servo.h> 
#include "Config.h"

class ServoManager {
private:
    Servo panServo;
    Servo tiltServo;
    bool isConnected = false; // 这里的 connected 代表初始化完成

public:
    void init();
    void setPan(int angle);
    void setTilt(int angle);
};

#endif