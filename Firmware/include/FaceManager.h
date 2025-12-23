#ifndef FACE_MANAGER_H
#define FACE_MANAGER_H

#include <U8g2lib.h>
#include <Adafruit_NeoPixel.h>
#include "Config.h"

enum RobotState { STATE_IDLE, STATE_RECORDING, STATE_THINKING, STATE_SPEAKING };

class FaceManager {
private:
    U8G2_SH1106_128X64_NONAME_F_HW_I2C* u8g2;
    Adafruit_NeoPixel* pixels;
    
    // 眨眼相关
    unsigned long lastBlink = 0;
    unsigned long nextBlinkTime = 3000;
    bool isBlinking = false;
    
    // 眼球看向
    unsigned long lastLook = 0;
    int targetPupilX = 0;
    int targetPupilY = 0;
    
    // 平滑插值变量
    float currentPupilX = 0;
    float currentPupilY = 0;
    float currentOpenRatio = 1.0;
    
    // 猫耳动画
    float earWiggle = 0;
    unsigned long lastEarWiggle = 0;
    
    // 表情状态
    int emotionState = 0; // 0=normal, 1=happy, 2=surprised
    
    // 绘制函数
    void drawPixelCatEars(float wiggle);
    void drawCuteEye(int x, int y, int pupilX, int pupilY, float openRatio, bool isLeft);
    void drawBlush();
    void drawMouth(int state, int frame);
    void drawSparkle(int x, int y, int size);
    void drawRecordingFace();
    void drawThinkingFace(unsigned long now);
    void drawSpeakingFace(unsigned long now);

public:
    void init();
    void update(RobotState state);
    void setEmotion(int emotion); // 外部设置表情
};

#endif