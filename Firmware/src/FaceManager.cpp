#include "FaceManager.h"
#include <Wire.h>

void FaceManager::init() {
    Wire.begin(I2C_SDA, I2C_SCL);
    
    u8g2 = new U8G2_SH1106_128X64_NONAME_F_HW_I2C(U8G2_R0, U8X8_PIN_NONE);
    u8g2->begin();
    u8g2->enableUTF8Print();

    pixels = new Adafruit_NeoPixel(1, RGB_PIN, NEO_GRB + NEO_KHZ800);
    pixels->begin();
    pixels->setPixelColor(0, pixels->Color(0, 0, 0));
    pixels->show();

    currentPupilX = 0;
    currentPupilY = 0;
    currentOpenRatio = 1.0;
    earWiggle = 0;
}

// ==================== 像素风猫耳 ====================
void FaceManager::drawPixelCatEars(float wiggle) {
    int offset = (int)(wiggle * 2); // 耳朵摆动幅度
    
    // 左耳 (像素三角形)
    // 外轮廓
    u8g2->drawBox(8, 12 + offset, 4, 4);
    u8g2->drawBox(12, 8 + offset, 4, 4);
    u8g2->drawBox(16, 4 + offset, 4, 4);
    u8g2->drawBox(20, 0 + offset, 4, 8);
    u8g2->drawBox(24, 4 + offset, 4, 4);
    u8g2->drawBox(12, 12 + offset, 12, 4);
    u8g2->drawBox(16, 8 + offset, 8, 4);
    // 内耳 (粉色区域用黑色表示层次)
    u8g2->setColorIndex(0);
    u8g2->drawBox(16, 10 + offset, 4, 4);
    u8g2->setColorIndex(1);
    
    // 右耳 (镜像)
    u8g2->drawBox(116, 12 - offset, 4, 4);
    u8g2->drawBox(112, 8 - offset, 4, 4);
    u8g2->drawBox(108, 4 - offset, 4, 4);
    u8g2->drawBox(104, 0 - offset, 4, 8);
    u8g2->drawBox(100, 4 - offset, 4, 4);
    u8g2->drawBox(100, 12 - offset, 12, 4);
    u8g2->drawBox(104, 8 - offset, 8, 4);
    // 内耳
    u8g2->setColorIndex(0);
    u8g2->drawBox(108, 10 - offset, 4, 4);
    u8g2->setColorIndex(1);
}

// ==================== 萌萌大眼睛 ====================
void FaceManager::drawCuteEye(int x, int y, int pupilX, int pupilY, float openRatio, bool isLeft) {
    int eyeW = 32;  // 更大的眼睛
    int eyeH = 28;
    int actualH = (int)(eyeH * openRatio);
    
    // 眨眼时画横线
    if (actualH < 4) {
        // 画一条弧线表示闭眼
        u8g2->drawLine(x - eyeW/2 + 4, y, x + eyeW/2 - 4, y);
        u8g2->drawLine(x - eyeW/2 + 2, y - 1, x - eyeW/2 + 4, y);
        u8g2->drawLine(x + eyeW/2 - 2, y - 1, x + eyeW/2 - 4, y);
        return;
    }
    
    // 眼白 (大圆角矩形)
    int yOffset = y - actualH/2;
    u8g2->drawRBox(x - eyeW/2, yOffset, eyeW, actualH, 8);
    
    // 瞳孔位置 (限制范围)
    int px = constrain(pupilX, -6, 6);
    int py = constrain(pupilY, -4, 4);
    int pupilSize = 12;
    
    // 瞳孔 (黑色大圆)
    u8g2->setColorIndex(0);
    u8g2->drawBox(x + px - pupilSize/2, y + py - pupilSize/2, pupilSize, pupilSize);
    
    // 高光点 (让眼睛有神) - 像素风格方块高光
    u8g2->setColorIndex(1);
    // 大高光
    u8g2->drawBox(x + px - pupilSize/2 + 2, y + py - pupilSize/2 + 1, 4, 4);
    // 小高光
    u8g2->drawBox(x + px + 2, y + py + 2, 2, 2);
}

// ==================== 腮红 ====================
void FaceManager::drawBlush() {
    // 左腮红 (像素点阵)
    u8g2->drawPixel(18, 42);
    u8g2->drawPixel(20, 44);
    u8g2->drawPixel(22, 42);
    u8g2->drawPixel(24, 44);
    u8g2->drawPixel(20, 40);
    u8g2->drawPixel(24, 40);
    
    // 右腮红
    u8g2->drawPixel(104, 42);
    u8g2->drawPixel(106, 44);
    u8g2->drawPixel(108, 42);
    u8g2->drawPixel(110, 44);
    u8g2->drawPixel(106, 40);
    u8g2->drawPixel(110, 40);
}

// ==================== 嘴巴 ====================
void FaceManager::drawMouth(int state, int frame) {
    int mouthX = 64;
    int mouthY = 52;
    
    switch(state) {
        case 0: // 普通 - 小猫嘴 ω
            // 像素风猫嘴
            u8g2->drawPixel(mouthX - 4, mouthY);
            u8g2->drawPixel(mouthX - 3, mouthY + 1);
            u8g2->drawPixel(mouthX - 2, mouthY + 2);
            u8g2->drawPixel(mouthX - 1, mouthY + 1);
            u8g2->drawPixel(mouthX, mouthY);
            u8g2->drawPixel(mouthX + 1, mouthY + 1);
            u8g2->drawPixel(mouthX + 2, mouthY + 2);
            u8g2->drawPixel(mouthX + 3, mouthY + 1);
            u8g2->drawPixel(mouthX + 4, mouthY);
            break;
            
        case 1: // 说话 - 张嘴动画
            {
                int openSize = 2 + (frame % 4) * 2;
                u8g2->drawRBox(mouthX - 6, mouthY - 2, 12, openSize + 4, 3);
                u8g2->setColorIndex(0);
                u8g2->drawBox(mouthX - 4, mouthY, 8, openSize);
                u8g2->setColorIndex(1);
                // 舌头
                if (openSize > 4) {
                    u8g2->drawBox(mouthX - 2, mouthY + openSize - 2, 4, 2);
                }
            }
            break;
            
        case 2: // 惊讶 - 小O嘴
            u8g2->drawCircle(mouthX, mouthY + 2, 4, U8G2_DRAW_ALL);
            break;
            
        case 3: // 开心 - 大笑
            u8g2->drawLine(mouthX - 8, mouthY, mouthX, mouthY + 6);
            u8g2->drawLine(mouthX, mouthY + 6, mouthX + 8, mouthY);
            u8g2->drawLine(mouthX - 6, mouthY + 1, mouthX + 6, mouthY + 1);
            break;
    }
}

// ==================== 闪闪发光特效 ====================
void FaceManager::drawSparkle(int x, int y, int size) {
    // 十字星星
    u8g2->drawLine(x - size, y, x + size, y);
    u8g2->drawLine(x, y - size, x, y + size);
    // 对角线
    int s2 = size * 0.7;
    u8g2->drawLine(x - s2, y - s2, x + s2, y + s2);
    u8g2->drawLine(x + s2, y - s2, x - s2, y + s2);
}

// ==================== 录音界面 ====================
void FaceManager::drawRecordingFace() {
    // 猫耳保持
    drawPixelCatEars(0);
    
    // 专注的眼睛 (半闭)
    // 左眼
    u8g2->drawRBox(26, 28, 28, 12, 4);
    u8g2->setColorIndex(0);
    u8g2->drawBox(34, 32, 10, 6);
    u8g2->setColorIndex(1);
    u8g2->drawBox(36, 33, 3, 3);
    
    // 右眼
    u8g2->drawRBox(74, 28, 28, 12, 4);
    u8g2->setColorIndex(0);
    u8g2->drawBox(82, 32, 10, 6);
    u8g2->setColorIndex(1);
    u8g2->drawBox(84, 33, 3, 3);
    
    // 认真听的嘴巴
    u8g2->drawLine(58, 52, 64, 55);
    u8g2->drawLine(64, 55, 70, 52);
    
    // 声波动画
    unsigned long t = millis();
    int wave1 = (t / 100) % 8;
    int wave2 = ((t + 150) / 100) % 8;
    int wave3 = ((t + 300) / 100) % 8;
    
    // 底部声波指示器
    u8g2->drawBox(52, 60 - wave1, 3, wave1 + 2);
    u8g2->drawBox(58, 60 - wave2, 3, wave2 + 2);
    u8g2->drawBox(64, 60 - wave3, 3, wave3 + 2);
    u8g2->drawBox(70, 60 - wave2, 3, wave2 + 2);
    u8g2->drawBox(76, 60 - wave1, 3, wave1 + 2);
}

// ==================== 思考界面 ====================
void FaceManager::drawThinkingFace(unsigned long now) {
    drawPixelCatEars(sin(now / 500.0) * 0.5);
    
    // 转动的眼球
    float angle = (now % 2000) / 2000.0 * 2 * PI;
    int lookX = cos(angle) * 5;
    int lookY = sin(angle) * 3;
    
    drawCuteEye(40, 34, lookX, lookY, 1.0, true);
    drawCuteEye(88, 34, lookX, lookY, 1.0, false);
    
    // 思考中的嘴巴 (歪嘴)
    u8g2->drawLine(60, 52, 68, 54);
    
    // 旋转的加载点
    int dotAngle = (now / 200) % 8;
    for (int i = 0; i < 8; i++) {
        float a = (i / 8.0) * 2 * PI;
        int dx = 64 + cos(a) * 24;
        int dy = 32 + sin(a) * 20;
        if (i == dotAngle || i == (dotAngle + 1) % 8 || i == (dotAngle + 2) % 8) {
            u8g2->drawBox(dx - 1, dy - 1, 3, 3);
        } else {
            u8g2->drawPixel(dx, dy);
        }
    }
    
    // 问号
    u8g2->setFont(u8g2_font_helvB08_tr);
    u8g2->drawStr(118, 20, "?");
}

// ==================== 说话界面 ====================
void FaceManager::drawSpeakingFace(unsigned long now) {
    // 耳朵随说话抖动
    float wiggle = sin(now / 100.0) * 1.5;
    drawPixelCatEars(wiggle);
    
    // 开心的眯眯眼 ^_^
    // 左眼
    u8g2->drawLine(28, 36, 38, 28);
    u8g2->drawLine(38, 28, 48, 36);
    u8g2->drawLine(28, 37, 38, 29);
    u8g2->drawLine(38, 29, 48, 37);
    
    // 右眼
    u8g2->drawLine(80, 36, 90, 28);
    u8g2->drawLine(90, 28, 100, 36);
    u8g2->drawLine(80, 37, 90, 29);
    u8g2->drawLine(90, 29, 100, 37);
    
    // 腮红
    drawBlush();
    
    // 说话的嘴巴
    int frame = (now / 120) % 6;
    drawMouth(1, frame);
    
    // 音符特效
    int noteY = 20 + ((now / 300) % 10);
    u8g2->setFont(u8g2_font_open_iconic_play_1x_t);
    u8g2->drawGlyph(10, noteY, 0x45); // 音符
    u8g2->drawGlyph(115, 30 - noteY + 20, 0x45);
}

// ==================== 主更新函数 ====================
void FaceManager::update(RobotState state) {
    u8g2->clearBuffer();
    unsigned long now = millis();
    
    float targetX = 0;
    float targetY = 0;
    float targetRatio = 1.0;
    
    switch(state) {
        case STATE_IDLE:
            {
                // === 猫耳动画 ===
                if (now - lastEarWiggle > 3000 + random(2000)) {
                    earWiggle = 1.0;
                    lastEarWiggle = now;
                }
                if (earWiggle > 0) earWiggle -= 0.1;
                drawPixelCatEars(earWiggle);
                
                // === 眨眼逻辑 ===
                if (now - lastBlink > nextBlinkTime) {
                    isBlinking = true;
                    lastBlink = now;
                    nextBlinkTime = random(2000, 5000);
                }
                if (isBlinking) {
                    float p = (float)(now - lastBlink) / 150.0;
                    if (p >= 1.0) {
                        targetRatio = 1.0;
                        isBlinking = false;
                    } else if (p < 0.5) {
                        targetRatio = 1.0 - (p * 2);
                    } else {
                        targetRatio = (p - 0.5) * 2;
                    }
                }
                
                // === 随机看方向 ===
                if (now - lastLook > 2000) {
                    if (random(0, 10) > 5) {
                        targetPupilX = random(-6, 6);
                        targetPupilY = random(-3, 3);
                    } else {
                        targetPupilX = 0;
                        targetPupilY = 0;
                    }
                    lastLook = now;
                }
                targetX = targetPupilX;
                targetY = targetPupilY;
                
                // === 平滑插值 ===
                currentPupilX += (targetX - currentPupilX) * 0.15;
                currentPupilY += (targetY - currentPupilY) * 0.15;
                currentOpenRatio += (targetRatio - currentOpenRatio) * 0.4;
                
                // === 绘制眼睛 ===
                drawCuteEye(40, 34, (int)currentPupilX, (int)currentPupilY, currentOpenRatio, true);
                drawCuteEye(88, 34, (int)currentPupilX, (int)currentPupilY, currentOpenRatio, false);
                
                // === 腮红 + 嘴巴 ===
                drawBlush();
                drawMouth(0, 0);
                
                // === LED 呼吸灯 (粉色) ===
                int breath = (sin(now / 1000.0 * PI) + 1) * 25;
                pixels->setPixelColor(0, pixels->Color(breath, breath/4, breath/2));
            }
            break;
            
        case STATE_RECORDING:
            drawRecordingFace();
            pixels->setPixelColor(0, pixels->Color(80, 0, 0)); // 红灯
            break;
            
        case STATE_THINKING:
            drawThinkingFace(now);
            {
                int pulse = (now / 100) % 2;
                pixels->setPixelColor(0, pixels->Color(0, 0, pulse ? 60 : 20)); // 蓝色闪烁
            }
            break;
            
        case STATE_SPEAKING:
            drawSpeakingFace(now);
            {
                // 彩虹灯
                int hue = (now / 20) % 256;
                uint32_t color = pixels->ColorHSV(hue * 256, 255, 80);
                pixels->setPixelColor(0, color);
            }
            break;
    }
    
    u8g2->sendBuffer();
    pixels->show();
}

void FaceManager::setEmotion(int emotion) {
    emotionState = emotion;
}