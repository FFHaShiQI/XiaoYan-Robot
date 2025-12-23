\# XiaoZhi Robot (小言机器人)



这是一个基于 ESP32 和 C# 上位机的桌面 AI 机器人项目。具备语音对话、视觉识别和头部舵机控制功能。



\## 📁 项目结构

\- \*\*Server/\*\*: C# 控制端 (Visual Studio 2022)

&nbsp; - 负责录音处理、语音转文字 (Whisper)、大模型对话 (Qwen)、TTS (火山引擎) 以及指令解析。

\- \*\*Firmware/\*\*: ESP32 固件 (PlatformIO / VS Code)

&nbsp; - 负责音频采集/播放、表情绘制 (OLED)、舵机控制及图像回传。



\## 🚀 快速开始



\### 1. 硬件准备

\- ESP32-S3 开发板 (N16R8)

\- INMP441 麦克风 \& MAX98357A 功放

\- SG90 舵机 x2 (Pan/Tilt)

\- SSD1306/SH1106 OLED 屏幕

\- USB 摄像头 (OV2640/OV5640)



\### 2. 配置 (重要!)

本项目为了安全，忽略了配置文件。请从模板复制并填入你的 Key：



\- \*\*Server 端\*\*: 

&nbsp; - 将 `Server/Config.sample.cs` 重命名为 `Server/Config.cs`

&nbsp; - 填入阿里云 API Key 和火山引擎 Token。

&nbsp; 

\- \*\*Firmware 端\*\*:

&nbsp; - 将 `Firmware/src/Config.sample.cpp` 重命名为 `Firmware/src/Config.cpp`

&nbsp; - 填入你的 WiFi 账号密码和 Server IP 地址。



\### 3. 编译与运行

1\. 使用 VS Code (PlatformIO) 打开 `Firmware` 目录，烧录到 ESP32。

2\. 使用 VS 2022 打开 `Server` 目录，运行控制台程序。

