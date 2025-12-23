namespace XiaoZhiServer
{
    public static class Config
    {
        // ================== 阿里云 Qwen 配置 ==================
        public const string ALIYUN_API_KEY = "YOUR_KEY";
        // 建议换成你最新的 Key，或者从环境变量读取

        // ================== 火山引擎 TTS 配置 ==================
        public const string VOLC_APPID = "YOUR APPID";
        public const string VOLC_TOKEN = "YOUR TOKEN";
        public const string VOLC_CLUSTER = "YOUR CLUSTER";
        public const string VOLC_VOICE_TYPE = "语音合成模型";

        // ================== 本地 STT 配置 ==================
        public const string WHISPER_MODEL_PATH = "WHISPER版本号";

        // ================== 网络配置 ==================
        public const string WS_SERVER_URL = "ws://0.0.0.0:8080";
    }
}