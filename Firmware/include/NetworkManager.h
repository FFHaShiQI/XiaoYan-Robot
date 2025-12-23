#ifndef NETWORK_MANAGER_H
#define NETWORK_MANAGER_H

#include <WiFi.h>
#include <WebSocketsClient.h>
#include "Config.h"

class NetworkManager {
public:
    WebSocketsClient webSocket; // 公开，方便 main 设置 callback

    void init();
    void loop();
    bool isConnected();
    
    void sendText(String text);
    void sendAudio(uint8_t* data, size_t len);
    void sendImage(uint8_t* data, size_t len);
};

#endif