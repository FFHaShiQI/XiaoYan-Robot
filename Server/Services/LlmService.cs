using System.Text;
using System.Text.Json;
using System.Text.Json.Nodes;

namespace XiaoZhiServer.Services
{
    public class LlmService
    {
        private readonly HttpClient _httpClient = new HttpClient();

        // 🧠 核心 Prompt：增加报时指令和舵机指令说明
        private const string SYSTEM_PROMPT =
            @"你是我的Ai助手小言，說話可愛俏皮，嚴禁使用分點清單（如1. 2. 3.）。

            【重要控制指令】
            你可以透過輸出特定指令來控制你的身體動作，請直接放入回覆中：
            1. [CMD:PAN:角度] - 控制水平轉頭 (0-180度，90為中間)。
            2. [CMD:TILT:角度] - 控制垂直點頭 (0-180度，90為中間)。
            3. [CMD:CAPTURE] - 如果需要看東西或拍照識別時輸出此指令。

            【視覺識別絕對禁令】
            1. 針對圖片問題，嚴禁超過 20 個字。
            2. 嚴禁使用『這張圖片、我看到、分析、觀察、顯示』等開場白。
            3. 嚴禁解釋背景，必須直接說出結果。
            4. 嚴禁分點敘述，回覆必須是一段完整的俏皮話。

            正確範例：
            用戶：『看看這是什麼』
            回答：『是一個亮紅色的新鮮大蘋果耶～』
 
            用戶：『看左邊』
            回答：『好喔，我看左邊了！[CMD:PAN:135]』
            ";

        public List<object> ChatHistory { get; private set; } = new List<object>();

        public LlmService()
        {
            ChatHistory.Add(new { role = "system", content = SYSTEM_PROMPT });
        }

        // Qwen-Turbo (纯文本)
        public async IAsyncEnumerable<string> ChatStreamAsync(string userText, CancellationToken token)
        {
            ChatHistory.Add(new { role = "user", content = userText });
            if (ChatHistory.Count > 15) ChatHistory.RemoveAt(1);

            string buffer = "";
            await foreach (var chunk in CallQwenApi("qwen-turbo", ChatHistory, token))
            {
                buffer += chunk;
                yield return chunk;
            }
            ChatHistory.Add(new { role = "assistant", content = buffer });
        }

        // Qwen-VL (视觉)
        public async IAsyncEnumerable<string> VisionStreamAsync(string prompt, byte[] imgData, CancellationToken token)
        {
            string forcedPrompt = prompt + " (請用台灣女友口吻，15字以內直接說出是什麼，禁止分點，禁止分析背景，禁止開場白)";
            string base64Img = Convert.ToBase64String(imgData);
            var messages = new[] {
                new { role = "user", content = new object[] {
                    new { image = $"data:image/jpeg;base64,{base64Img}" },
                    new { text = forcedPrompt }
                }}
            };

            await foreach (var chunk in CallQwenApi("qwen-vl-max", messages, token))
            {
                yield return chunk;
            }
        }

        private async IAsyncEnumerable<string> CallQwenApi(string model, object messages, CancellationToken token)
        {
            var requestData = new
            {
                model = model,
                input = new { messages = messages },
                parameters = new { result_format = "text", incremental_output = true }
            };

            if (model == "qwen-vl-max")
            {
                requestData = new { model = model, input = new { messages = messages }, parameters = new { result_format = "message", incremental_output = true } };
            }

            var request = new HttpRequestMessage(HttpMethod.Post,
                model.Contains("vl") ?
                "https://dashscope.aliyuncs.com/api/v1/services/aigc/multimodal-generation/generation" :
                "https://dashscope.aliyuncs.com/api/v1/services/aigc/text-generation/generation");

            request.Headers.Add("Authorization", $"Bearer {Config.ALIYUN_API_KEY}");
            request.Headers.Add("X-DashScope-SSE", "enable");
            request.Content = new StringContent(JsonSerializer.Serialize(requestData), Encoding.UTF8, "application/json");

            using var response = await _httpClient.SendAsync(request, HttpCompletionOption.ResponseHeadersRead, token);
            using var stream = await response.Content.ReadAsStreamAsync(token);
            using var reader = new StreamReader(stream);

            while (!reader.EndOfStream && !token.IsCancellationRequested)
            {
                var line = await reader.ReadLineAsync();
                if (string.IsNullOrEmpty(line) || !line.StartsWith("data:")) continue;

                string text = null;
                try
                {
                    var json = JsonNode.Parse(line.Substring(5).Trim());
                    if (model.Contains("vl"))
                        text = json?["output"]?["choices"]?[0]?["message"]?["content"]?[0]?["text"]?.ToString();
                    else
                        text = json?["output"]?["text"]?.ToString();
                }
                catch { }

                if (!string.IsNullOrEmpty(text)) yield return text;
            }
        }
    }
}