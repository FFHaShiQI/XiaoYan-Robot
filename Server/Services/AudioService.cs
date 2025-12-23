using System.Text;
using System.Text.Json;
using Whisper.net;
using Whisper.net.Ggml;

namespace XiaoZhiServer.Services
{
    public class AudioService
    {
        private readonly WhisperFactory _whisperFactory;
        private readonly WhisperProcessor _processor;
        private readonly HttpClient _httpClient;

        public AudioService()
        {
            // 1. 🔥 先初始化这个，保证它绝对不为空
            _httpClient = new HttpClient();

            try
            {
                // 2. 再尝试加载模型（如果这里报错，会在控制台打印，不会让整个程序崩掉）
                Console.WriteLine($"[System] Loading Whisper Model: {Config.WHISPER_MODEL_PATH}");
                _whisperFactory = WhisperFactory.FromPath(Config.WHISPER_MODEL_PATH);
                _processor = _whisperFactory.CreateBuilder().WithLanguage("zh").Build();
                Console.WriteLine("[System] Whisper Loaded!");
            }
            catch (Exception ex)
            {
                Console.WriteLine($"[Error] Whisper 模型加载失败: {ex.Message}");
                // 可以在这里决定是否要抛出异常或者降级处理
            }
        }

        // === STT: 语音转文字 ===
        public async Task<string> TranscribeAsync(byte[] pcmData)
        {
            // 将 16bit PCM 转 float
            int sampleCount = pcmData.Length / 2;
            float[] floatSamples = new float[sampleCount];
            for (int i = 0; i < sampleCount; i++)
            {
                floatSamples[i] = BitConverter.ToInt16(pcmData, i * 2) / 32768.0f;
            }

            string fullText = "";
            await foreach (var result in _processor.ProcessAsync(floatSamples))
            {
                fullText += result.Text;
            }
            return fullText.Trim();
        }

        // === TTS: 文字转语音 (火山引擎) ===
        public async Task<byte[]> GenerateTtsAsync(string text, CancellationToken token)
        {
            var requestPayload = new
            {
                app = new { appid = Config.VOLC_APPID, token = Config.VOLC_TOKEN, cluster = Config.VOLC_CLUSTER },
                user = new { uid = "esp32_user" },
                audio = new
                {
                    voice_type = Config.VOLC_VOICE_TYPE,
                    encoding = "pcm",
                    speed_ratio = 1.0,
                    volume_ratio = 1.0, // 这里音量拉满，由 ESP32 端控制缩放
                    pitch_ratio = 1.0,
                    rate = 16000
                },
                request = new
                {
                    reqid = Guid.NewGuid().ToString(),
                    text = text,
                    text_type = "plain",
                    operation = "query",
                    with_frontend = 1,
                    frontend_type = "unitTson"
                }
            };

            var content = new StringContent(JsonSerializer.Serialize(requestPayload), Encoding.UTF8, "application/json");
            _httpClient.DefaultRequestHeaders.Remove("Authorization");
            _httpClient.DefaultRequestHeaders.TryAddWithoutValidation("Authorization", "Bearer; " + Config.VOLC_TOKEN);

            try
            {
                var response = await _httpClient.PostAsync("https://openspeech.bytedance.com/api/v1/tts", content, token);
                if (!response.IsSuccessStatusCode) return null;

                var json = await response.Content.ReadAsStringAsync(token);
                using var doc = JsonDocument.Parse(json);
                if (doc.RootElement.TryGetProperty("data", out var dataEl))
                {
                    string base64 = dataEl.GetString();
                    return string.IsNullOrEmpty(base64) ? null : Convert.FromBase64String(base64);
                }
            }
            catch { }
            return null;
        }
    }
}