using System.Text.RegularExpressions;
using Fleck;

namespace XiaoZhiServer.Services
{
    public class CommandParser
    {
        // 匹配 [CMD:PAN:90] 等格式
        private static readonly Regex CmdRegex = new Regex(@"\[CMD:(.*?)\]", RegexOptions.Compiled);

        public async Task<string> ProcessAndSendCommandsAsync(IWebSocketConnection socket, string rawText)
        {
            if (string.IsNullOrEmpty(rawText)) return "";

            // 1. 处理报时功能 (Function Calling)
            // 如果 AI 回复了 [CMD:TIME]，我们把它变成真正的当前时间
            if (rawText.Contains("[CMD:TIME]"))
            {
                string timeStr = DateTime.Now.ToString("t"); // 例如 "15:30"
                // 替换掉暗号，变成人话
                rawText = rawText.Replace("[CMD:TIME]", $"现在是 {timeStr} 啦。");
            }

            // 2. 提取硬件指令并发送
            var matches = CmdRegex.Matches(rawText);
            foreach (Match match in matches)
            {
                string cmdContent = match.Groups[1].Value; // 如 "PAN:90"

                // 如果是已经被替换过的 TIME 残留（理论上不会有，但做个保险），跳过
                if (cmdContent == "TIME") continue;

                string fullCommand = $"CMD:{cmdContent}";
                Console.WriteLine($"[Action] Sending Hardware Command: {fullCommand}");
                await socket.Send(fullCommand);
            }

            // 3. 清洗文本：把所有 [CMD:...] 删掉，只留下纯文本给 TTS 读
            string cleanText = CmdRegex.Replace(rawText, "").Trim();

            return cleanText;
        }
    }
}