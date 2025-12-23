#ifndef CAMERA_MANAGER_H
#define CAMERA_MANAGER_H

#include "esp_camera.h"
#include "Config.h"

class CameraManager {
public:
    void init();
    // 获取照片数据，如果没有则返回 NULL
    camera_fb_t* capture(); 
    // 释放照片内存（必须调用，否则会内存溢出）
    void free(camera_fb_t* fb);
};

#endif