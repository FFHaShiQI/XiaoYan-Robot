using Fleck;
using XiaoZhiServer.Services;
using System.Text.RegularExpressions;
using System.Threading.Channels;
using NAudio.Wave;

namespace XiaoZhiServer
{
    class Program
    {
        static AudioService _audioService = new AudioService();
        static LlmService _llmService = new LlmService();
        static CommandParser _cmdParser = new CommandParser();

        static List<byte> _audioBuffer = new List<byte>();
        static TaskCompletionSource<byte[]> _imageTcs;
        static CancellationTokenSource _cts;

        static void Main(string[] args)
        {
            Console.Title = "XiaoZhi-Server (Brain + Body)";
            var server = new WebSocketServer(Config.WS_SERVER_URL);

            server.Start(socket =>
            {
                Console.WriteLine($"[Connected] {socket.ConnectionInfo.ClientIpAddress}");

                socket.OnBinary = (data) =>
                {
                    if (data.Length == 0) return;
                    // 解析包头 (main.cpp: sendAudio -> 0x01, sendImage -> 0x02)
                    byte header = data[0];
                    byte[] payload = data.Skip(1).ToArray();

                    if (header == 0x01) // 音频
                    {
                        lock (_audioBuffer) _audioBuffer.AddRange(payload);
                        Console.Write(".");
                    }
                    else if (header == 0x02) // 图片
                    {
                        Console.WriteLine($"\n[Image] Received {payload.Length} bytes.");
                        _imageTcs?.TrySetResult(payload);
                    }
                };

                socket.OnMessage = async (msg) =>
                {
                    if (msg == "START") // 开始录音
                    {
                        Console.WriteLine("\n>>> [触摸按下] 开始录音...");
                        _cts?.Cancel();
                        _cts = new CancellationTokenSource();
                        lock (_audioBuffer) _audioBuffer.Clear();
                        Console.WriteLine("\n>>> Listening...");
                    }
                    else if (msg == "END") // 结束录音，开始处理
                    {
                        Console.WriteLine("\n<<< [触摸释放] 处理录音...");
                        Console.WriteLine("\n<<< Thinking...");

                        // 如果没有开始过，就直接无视结束信号
                        if (_cts == null)
                        {
                            Console.WriteLine("[Warn] 收到无效的 END 信号，已忽略");
                            return;
                        }

                        byte[] pcm;
                        lock (_audioBuffer)
                        {
                            pcm = _audioBuffer.ToArray();
                        }

                        if (pcm.Length > 0)
                        {
                            try
                            {
                                // 创建 recordings 文件夹（如果没有的话）
                                string dir = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "recordings");
                                if (!Directory.Exists(dir)) Directory.CreateDirectory(dir);

                                // 生成带时间戳的文件名：record_15-30-01.wav
                                string filename = Path.Combine(dir, $"record_{DateTime.Now:HH-mm-ss}.wav");

                                // 使用 NAudio 写入标准 WAV 文件
                                // 参数：16000Hz采样率, 16位深度, 单声道
                                using (var writer = new WaveFileWriter(filename, new WaveFormat(16000, 16, 1)))
                                {
                                    writer.Write(pcm, 0, pcm.Length);
                                }

                                Console.WriteLine($"[Debug] 录音已保存: {filename}");
                            }
                            catch (Exception ex)
                            {
                                Console.WriteLine($"[Error] 保存录音失败: {ex.Message}");
                            }

                            _ = ProcessPipeline(socket, pcm, _cts.Token);
                        }
                    }
                };
            });

            Console.WriteLine("Server Started! Press Enter to exit.");
            Console.ReadLine();
        }

        static async Task ProcessPipeline(IWebSocketConnection socket, byte[] pcm, CancellationToken token)
        {
            try
            {
                // 1. STT 转写
                string userText = await _audioService.TranscribeAsync(pcm);
                if (string.IsNullOrWhiteSpace(userText)) return;

                Console.ForegroundColor = ConsoleColor.Green;
                Console.WriteLine($"[User]: {userText}");
                Console.ResetColor();

                // 2. 意图判断
                bool needVision = Regex.IsMatch(userText, @"(看看|瞧瞧|识别|拍一张|拍个照|读取|帮我看|这是啥|这是什么)");

                // 3. 准备 TTS 管道
                var ttsChannel = Channel.CreateUnbounded<string>();
                var ttsTask = ProcessTtsLoop(socket, ttsChannel.Reader, token);

                // 4. LLM 生成流
                IAsyncEnumerable<string> llmStream;
                if (needVision)
                {
                    Console.WriteLine("[System] Requesting Camera...");
                    await socket.Send("CMD:CAPTURE"); // 发送拍照指令

                    _imageTcs = new TaskCompletionSource<byte[]>();
                    // 等待图片回传，超时 5秒
                    var completedTask = await Task.WhenAny(_imageTcs.Task, Task.Delay(5000));

                    if (completedTask == _imageTcs.Task)
                    {
                        var imgData = await _imageTcs.Task;
                        llmStream = _llmService.VisionStreamAsync(userText, imgData, token);
                    }
                    else
                    {
                        await ttsChannel.Writer.WriteAsync("抱歉，我没看清，能再说一次吗？");
                        ttsChannel.Writer.Complete();
                        return;
                    }
                }
                else
                {
                    llmStream = _llmService.ChatStreamAsync(userText, token);
                }

                // 5. 流式处理：积攒文本 -> 解析指令 -> 发送TTS
                string buffer = "";
                string ttsBuffer = "";
                await foreach (var chunk in llmStream)
                {
                    if (token.IsCancellationRequested) break;
                    buffer += chunk;

                    // 智能缓冲判断：
                    // 1. 必须遇到标点符号
                    // 2. 且当前不能处于 [CMD... 指令的中间
                    bool hasPunctuation = Regex.IsMatch(buffer, @"[，。？！,?!:：\n]");
                    bool bracketClosed = buffer.LastIndexOf('[') <= buffer.LastIndexOf(']');

                    if (hasPunctuation && bracketClosed)
                    {
                        string cleanText = await _cmdParser.ProcessAndSendCommandsAsync(socket, buffer);
                        buffer = "";
                        if (!string.IsNullOrWhiteSpace(cleanText))
                        {
                            ttsBuffer += cleanText;
                            bool isSentenceEnd = Regex.IsMatch(cleanText, @"[。？！]$");
                            if (ttsBuffer.Length >= 20 || isSentenceEnd)
                            {
                                await ttsChannel.Writer.WriteAsync(ttsBuffer, token);
                                ttsBuffer = "";
                            }
                        }
                    }
                }
                // 处理残留文本
                if (!string.IsNullOrWhiteSpace(buffer))
                {
                    string cleanText = await _cmdParser.ProcessAndSendCommandsAsync(socket, buffer);
                    ttsBuffer += cleanText;
                }
                if (!string.IsNullOrWhiteSpace(ttsBuffer))
                {
                    await ttsChannel.Writer.WriteAsync(ttsBuffer, token);
                }
                ttsChannel.Writer.Complete();
                await ttsTask;
            }
            catch (Exception ex)
            {
                Console.WriteLine($"[Error] {ex.Message}");
            }
        }

        static async Task ProcessTtsLoop(IWebSocketConnection socket, ChannelReader<string> reader, CancellationToken token)
        {
            // 🔴 100ms 静音填充 (16000采样率 × 2字节 × 0.1秒 = 3200 bytes)
            byte[] silence = new byte[2560];

            await foreach (var text in reader.ReadAllAsync(token))
            {
                Console.WriteLine($"[AI]: {text}");
                byte[] audio = await _audioService.GenerateTtsAsync(text, token);
                if (audio != null)
                {
                    // 🔴 先发一小段静音，防止开头被吃
                    await socket.Send(silence);

                    int chunkSize = 4096;
                    for (int i = 0; i < audio.Length; i += chunkSize)
                    {
                        if (token.IsCancellationRequested) break;
                        int size = Math.Min(chunkSize, audio.Length - i);
                        byte[] chunk = new byte[size];
                        Array.Copy(audio, i, chunk, 0, size);
                        await socket.Send(chunk);
                        await Task.Delay(5);
                    }

                    // 🔴 再发一小段静音，防止结尾被吃
                    await socket.Send(silence);

                    int estimatedMs = (audio.Length * 1000) / 32000;
                    await Task.Delay(estimatedMs * 30 / 100);
                }
            }
        }
    }
}