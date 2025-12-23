#include "NetworkManager.h"
#include "Config.h"
void NetworkManager::init() {
    // 1. 连接 WiFi
    WiFi.begin(ssid,password);
    Serial.print("Connecting to WiFi");
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.println("\nWiFi Connected!");

    // 2. 连接 WebSocket
    webSocket.begin(server_ip, server_port, "/");
    webSocket.setReconnectInterval(5000);
}

void NetworkManager::loop() {
    webSocket.loop();
}

bool NetworkManager::isConnected() {
    return WiFi.status() == WL_CONNECTED; 
    // WebSocket 状态在 main 的 callback 里更准确
}

void NetworkManager::sendText(String text) {
    webSocket.sendTXT(text);
}

void NetworkManager::sendAudio(uint8_t* data, size_t len) {
    // 构造包头 0x01
    uint8_t* packet = (uint8_t*)malloc(len + 1);
    if(packet) {
        packet[0] = 0x01;
        memcpy(packet + 1, data, len);
        webSocket.sendBIN(packet, len + 1);
        free(packet);
    }
}

void NetworkManager::sendImage(uint8_t* data, size_t len) {
    // 构造包头 0x02
    uint8_t* packet = (uint8_t*)malloc(len + 1);
    if(packet) {
        packet[0] = 0x02;
        memcpy(packet + 1, data, len);
        webSocket.sendBIN(packet, len + 1);
        free(packet);
    }
}