# 音效

| 项目 | 信息 |
| --- | --- |
| 原文 | [Audio](https://learnopengl.com/In-Practice/2D-Game/Audio) |
| 作者 | Joey de Vries |
| 翻译 | [包纸](https://github.com/ShirokoSama) |
| 校对 | 暂无 |
| 来源 | [LearnOpenGL CN 中文站](https://learnopengl-cn.github.io/06%20In%20Practice/2D-Game/09%20Audio/) |
| 本仓库示例 | [`07_in_practice__13_audio`](../../apps/07_in_practice/13_audio/main.cpp) |

> **中文底本原注：** 本节暂未进行完全的重写，错误可能会很多。如果可能的话，请对照原文进行阅读。如果有报告本节的错误，将会延迟至重写之后进行处理。

无论我们将游戏音量调到多大，我们都不会听到来自游戏的任何音效。我们已经展示了这么多内容，但没有任何音频，游戏仍显得有些空洞。在本节教程中，我们将解决这个问题。

**OpenGL 不提供音频支持。** 如果自己处理音频，我们就得手动将音频文件读入字节数组，处理并将其转化为音频流，还要适当地管理多个音频流以供我们的游戏使用。然而这有些复杂，并且需要一些底层的音频工程知识。

如果你乐意，你可以手动为不同格式的音频文件编写加载和解码代码。然而，原例将使用一个叫作 irrKlang 的音频管理库。

**背景音乐只需在游戏开始时启动一次循环播放，音效则在相应的事件发生时播放。** 下面先按原例了解 irrKlang。直接运行[本仓库示例](#本仓库示例)时，Windows 自带的音频组件会完成同样的工作，无需另装 irrKlang。

## irrKlang

![irrKlang 音频引擎标志](../img/07/13/irrklang.png)

irrKlang 是一个高级二维和三维声音引擎和音频库，可以在 Windows、macOS 和 Linux 上播放 WAV、MP3、Ogg Vorbis 和 FLAC 等格式的文件。它还有一些可以自由调整的音频效果，如混响、回声和失真。具体可用的效果取决于音频后端。

> **重要：** 3D 音频意味着音源可以有一个三维位置，声音可以根据音源相对于听者的方向和距离改变声像和音量，使其在一个 3D 世界里显得自然（想想 3D 世界中的枪声，通常你可以从音效中听出它来自什么方向）。在第一人称游戏中，我们通常让听者跟随相机。这里的背景音乐和提示音都用二维播放。

irrKlang 是一个易于使用的音频库，只需几行代码便可播放大多数音频文件，这使它成为我们 Breakout 游戏的完美选择。请注意，irrKlang 的[许可证](https://www.ambiera.com/irrklang/license.html)有一定限制。非商业产品可以免费使用，商业产品则需要购买 irrKlang Pro 许可。原例和本教程系列按非商业用途使用标准版。

原例使用的是 irrKlang 1.5。由于 irrKlang 并不开源，我们无法自己编译这个库。幸运的是，他们提供了不少预编译的库文件。现在[下载页面](https://www.ambiera.com/irrklang/downloads.html)列出的是 1.6，并注明仅向已有许可的用户提供下载。

如果你已经有适用于 Windows 的 irrKlang SDK，需要引入 irrKlang 的头文件，将匹配编译器和目标架构的库文件（原例为 `irrKlang.lib`）添加到链接器设置中，并将 `irrKlang.dll` 复制到适当的目录下（通常和 `.exe` 在同一目录下）。需要注意的是，如果你想要加载 MP3 文件，则还需要让引擎找到 `ikpMP3.dll` 插件。

## 添加音乐

为了这个游戏，原作者特制了一段短短的音乐，让游戏更富有活力。在[这里](https://learnopengl.com/audio/in-practice/breakout/breakout.mp3)你可以找到原例用作游戏背景音乐的音轨。这个音轨会在游戏开始时播放并不断循环直到游戏结束。你也可以用自己的音频替换它。

[试听原例的背景音乐 · breakout.mp3](https://learnopengl.com/audio/in-practice/breakout/breakout.mp3)

利用 irrKlang 库将其添加到 Breakout 游戏里非常简单。我们引入相应的头文件，调用 `irrklang::createIrrKlangDevice` 创建声音引擎，并使用这个引擎加载、播放音频。

按原例的目录布局，具体步骤如下。

1. 引入 `<irrklang/irrKlang.h>`。如果配置的包含目录已经指向头文件所在目录，直接引入 `<irrKlang.h>` 即可。C++ 命名空间是小写的 `irrklang`。
2. 用 `irrklang::ISoundEngine*` 保存 `irrklang::createIrrKlangDevice()` 返回的指针，原例把它叫作 `SoundEngine`。如果返回空指针，报告初始化失败，不再通过它调用播放函数。
3. 在 `Game::Init` 中调用 `SoundEngine->play2D("audio/breakout.mp3", true)`。这个相对路径从进程的工作目录算起。
4. 让引擎在游戏循环期间一直存在。退出时调用 `SoundEngine->drop()` 释放引擎，见 [irrKlang 的 C++ 入门示例](https://www.ambiera.com/irrklang/tutorial-helloworld.html)。

在这里，我们创建了一个 `SoundEngine`，用于管理所有与音频相关的代码。一旦我们初始化了引擎，便可以调用 [`play2D`](https://www.ambiera.com/irrklang/docu/classirrklang_1_1_i_sound_engine.html) 函数播放音频。第一个参数为文件名，第二个参数为是否循环播放。

把第二个参数设为 `true`，一遍放完后就会从头开始。换成 `false` 或省略这个参数，声音只播放一遍。这个参数的类型是 C++ 的 `bool`，不需要 OpenGL 的 `GL_TRUE`。

注意区分两个返回值。创建设备时返回空指针表示失败。按这里的默认设置，`play2D` 不要求跟踪这次播放，即使成功也可以返回空指针，详见 [irrKlang 常见问题](https://www.ambiera.com/irrklang/faq.html)。

这就是全部了！现在运行游戏会使你的耳机或扬声器迸发出声波。

**本仓库怎样播放同一类声音？** 在 [`game::init`](../../apps/07_in_practice/13_audio/main.cpp) 末尾，我们调用 `audio.init()`。这里用 Media Foundation 把文件解码为 PCM，也就是按时间顺序排列的声音采样值，再让 XAudio2 把几路声音混合起来，送往默认输出设备。

下面是 `audio_engine::init`。创建输出声部后，给背景音乐分配一个源声部，给每种短音效各分配四个。可以把一个源声部想成一台独立的播放器。同一段声音还没放完时，另一个声部就可以从头播放它。

```cpp
    /** @brief 只在游戏启动时调用一次。无默认输出时仍可观察事件和画面。 */
    void init() {
        const HRESULT result{CoInitializeEx(nullptr, COINIT_MULTITHREADED)};
        // 线程可能已按另一种模型初始化 COM，只有成功的调用才需要配对释放。
        if (result != RPC_E_CHANGED_MODE) {
            check_audio(result, "Initialize COM");
            owns_com = true;
        }
        check_audio(XAudio2Create(&engine, 0U, XAUDIO2_DEFAULT_PROCESSOR), "Create XAudio2");
        IXAudio2MasteringVoice* output{};
        const HRESULT status{engine->CreateMasteringVoice(&output)};
        if (FAILED(status)) {
            std::cerr << "No audio output (HRESULT 0x" << std::hex << status << std::dec
                      << "), continuing silently\n";
            return;
        }
        master.reset(output);
        check_audio(MFStartup(MF_VERSION), "Start Media Foundation");
        media_started = true;
        load(music, "orbit.mp3", 1U);
        constexpr std::array files{"brick.mp3", "solid.wav", "pickup.wav", "paddle.wav"};
        for (std::size_t i{0U}; i < files.size(); ++i)
            load(effects[i], files[i], 4U);
        music.play(true);
    }
```

以 [`orbit.mp3`](../../assets/audio/in_practice/orbit.mp3) 为例，`load` 在仓库的 `assets/audio/in_practice/` 下找到文件。`sound_clip::load` 打开文件，选取第一条音轨，请求解码后的 PCM 格式。即使两个文件都以 `.mp3` 结尾，解码后的采样率和声道数也可能不同。

```cpp
        ComPtr<IMFSourceReader> reader;
        check_audio(MFCreateSourceReaderFromURL(path.c_str(), nullptr, &reader), "Open audio");
        ComPtr<IMFMediaType> type;
        check_audio(MFCreateMediaType(&type), "Create media type");
        check_audio(type->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio), "Select audio");
        check_audio(type->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM), "Select PCM");
        constexpr DWORD stream{static_cast<DWORD>(MF_SOURCE_READER_FIRST_AUDIO_STREAM)};
        check_audio(reader->SetCurrentMediaType(stream, nullptr, type.Get()), "Request PCM");
        ComPtr<IMFMediaType> actual;
        check_audio(reader->GetCurrentMediaType(stream, &actual), "Read PCM format");
```

接下来用 `ReadSample` 反复读取样本，把每次得到的字节追加到 `pcm`，直到流结束。我们用解码器实际返回的格式创建源声部。启动时队列还是空的，因此这一步还听不到声音。

```cpp
        voices.reserve(count);
        for (std::size_t i{0U}; i < count; ++i) {
            IXAudio2SourceVoice* voice{};
            check_audio(engine.CreateSourceVoice(&voice, wave.get()), "Create source voice");
            voices.emplace_back(voice);
            // XAudio2: 声部可先启动。队列为空时无声，提交数据后异步播放。
            check_audio(voice->Start(), "Start source voice");
        }
```

最后，`music.play(true)` 把这段音乐交给空闲的声部。`LoopCount` 设为 `XAUDIO2_LOOP_INFINITE` 时，默认循环范围是整个缓冲区。设为 0 表示没有额外的重复，仍然会播放第一遍。

```cpp
    /** @brief 复用空闲声部。都在播放时略过本次触发，不打断上一声或积压过时的反馈。 */
    void play(bool loop = false) const {
        for (const auto& voice : voices) {
            XAUDIO2_VOICE_STATE state{};
            voice->GetState(&state, XAUDIO2_VOICE_NOSAMPLESPLAYED);
            if (state.BuffersQueued != 0U)
                continue;
            XAUDIO2_BUFFER buffer{};
            buffer.AudioBytes = static_cast<UINT32>(pcm.size());
            buffer.pAudioData = pcm.data();
            buffer.Flags = XAUDIO2_END_OF_STREAM;
            buffer.LoopCount = loop ? XAUDIO2_LOOP_INFINITE : 0U;
            check_audio(voice->SubmitSourceBuffer(&buffer), "Queue sound");
            return;
        }
    }
```

> **进阶（缓冲区的寿命）：** **提交成功后，声音数据还要留在内存中。** 函数返回时，局部的 `XAUDIO2_BUFFER` 描述符可以销毁，`pAudioData` 指向的采样数据却还在被异步读取。本例加载好一段声音后就不再改动它的 `pcm`，退出时先销毁源声部，再释放样本。详见 [SubmitSourceBuffer](https://learn.microsoft.com/en-us/windows/win32/api/xaudio2/nf-xaudio2-ixaudio2sourcevoice-submitsourcebuffer)。

## 添加音效

我们还没有结束，因为音乐本身并不能使游戏完全充满活力。我们希望在游戏发生一些有趣事件时播放音效，作为给玩家的额外反馈，比如撞击砖块、获得道具时。下面你可以找到我们需要的所有音效（原作者标注来自 Freesound.org）：

[bleep.mp3](https://learnopengl.com/audio/in-practice/breakout/bleep.mp3)：小球撞击非实心砖块时的音效。[试听原音](https://learnopengl.com/audio/in-practice/breakout/bleep.mp3) · [本例 brick.mp3](../../assets/audio/in_practice/brick.mp3)

[solid.wav](https://learnopengl.com/audio/in-practice/breakout/solid.wav)：小球撞击实心砖块时的音效。[试听原音](https://learnopengl.com/audio/in-practice/breakout/solid.wav) · [本例 solid.wav](../../assets/audio/in_practice/solid.wav)

[powerup.wav](https://learnopengl.com/audio/in-practice/breakout/powerup.wav)：获得道具时的音效。[试听原音](https://learnopengl.com/audio/in-practice/breakout/powerup.wav) · [本例 pickup.wav](../../assets/audio/in_practice/pickup.wav)

[bleep.wav](https://learnopengl.com/audio/in-practice/breakout/bleep.wav)：小球在挡板上反弹时的音效。[试听原音](https://learnopengl.com/audio/in-practice/breakout/bleep.wav) · [本例 paddle.wav](../../assets/audio/in_practice/paddle.wav)

每当发生这四种碰撞之一时，我们都会播放相应的音效。原作者把更新后的代码放在了[这里](https://learnopengl.com/code_viewer.php?code=in-practice/breakout/game_audio)，你应该可以轻松地找到相应的添加音效的地方。

原例仍然使用 `play2D`，只是把文件名换成相应的音效，第二个参数改为 `false`。注意，`bleep.mp3` 和 `bleep.wav` 的名字很像，却对应两次不同的碰撞。

先看 `game::hit_bricks`。普通砖被打碎时播放一个短促的上滑音，坚固砖则在触发画面晃动的同时发出低沉的撞击声。穿透道具只让球穿过普通砖，并没有取消打碎砖块时的音效。

```cpp
        if (!brick.solid) {
            brick.destroyed = true;
            spawn_power_ups(brick);
            sound(cue::brick);
        } else {
            shake_steps = shake_duration;
            sound(cue::solid);
        }
        if (!(ball->pass_through && !brick.solid))
            resolve_brick(*ball, brick, dir, diff_vector);
```

再看 `game::do_collisions`。挡板接住道具时，播放一串上行的音符。上一节里，加速道具会立刻生效，`activate_power_up` 返回 `false`，表示无需继续计时。如果把播放写在返回值为真的条件里，加速道具就没有声音了。即使互斥规则阻止新效果生效，挡板也确实接住了道具。

```cpp
        if (touches(*player, item)) {
            item.activated = activate_power_up(item);
            sound(cue::pickup);
            item.destroyed = true;
            title_dirty = true;
        }
```

最后，小球落到挡板上时播放一个下滑音。粘性道具生效时，小球会停在挡板上，接球的一刻仍然有这一声。

```cpp
        if (bounce_on_paddle(*ball, *player)) {
            ball->stuck = ball->sticky;
            sound(cue::paddle);
            if (ball->stuck)
                ball->position = on_paddle(*player, ball->radius);
            title_dirty = true;
        }
```

> **常见误解：** 挡板上一直有个球，就要一直播放接球音吗？只有 `bounce_on_paddle` 判定这次接球成立时才播放。把播放写进绘制函数，即使画面暂停，也可能在每一帧重新触发声音。

> **进阶（声音重叠）：** **一段音效只需解码一次，几次播放可以各有自己的进度。** 例如同时接住两个道具，第一个声部的队列中已经有数据，第二次播放会找到另一个空闲声部。两者读的是同一份采样数据。本例每种音效最多同时播放四次，再有同类事件就略过这一次，避免等到画面已经变化才听到迟来的反馈。

把这些集成在一起后我们的游戏显得更完整了，就像这样：

[原例演示视频 · 循环音乐与四种事件音效（MP4，含声音）](../img/07/13/audio.mp4)

irrKlang 提供了一些更精细的音频管理功能，如内存管理、声音特效和声音事件回调。看看他们的 C++ [教程](https://www.ambiera.com/irrklang/tutorials.html)并尝试一些功能吧。

## 本仓库示例

[示例源码](../../apps/07_in_practice/13_audio/main.cpp)沿用[上一节](12_powerups.md)的场景和操作，使用[本仓库合成的音乐和提示音](../img/07/README.md#13-音效)。在装有 Media Foundation 的 Windows 10 或更高版本上，按[构建指南](../build.md)准备依赖后，在仓库根目录运行以下命令。

```powershell
cmake --preset mingw-gcc-debug
cmake --build --preset mingw-gcc-debug --target 07_in_practice__13_audio
.\build\mingw-gcc-debug\apps\07_in_practice\13_audio\07_in_practice__13_audio.exe
```

**先听音乐，再分辨四个事件。** 启动后先不发球，听背景音乐循环。按 M 暂停音乐，依次按主键盘上的 7、8、9、0 试听。再按 M 继续音乐，按下表在场景中重现同样的声音。窗口标题显示最近一次触发的事件。

| 试听键 | 标题 | 在场景中重现 |
| --- | --- | --- |
| 7 | `Brick` | 第 1 份布局按 R 复位，按 V 竖直发射。正上方的普通砖消失时响一声 |
| 0 | `Paddle` | 保持挡板不动，等球落回挡板 |
| 8 | `Solid` | 按 L 到第 2 份布局，按空格朝右上方发射。撞到坚固砖时观察画面晃动 |
| 9 | `Pickup` | 按 R，再按 2 放出粘性道具。挡板接住它时变为粉色。再试一次，按住 A 移开挡板，比较漏接时的声音 |

用 A/D 移动挡板，贴板时按 F 换向。1–6 指定道具，G 展示全部。P 暂停或继续模拟，N 单步，均不暂停音乐。R 复位当前布局，L 切换布局，都不会重播音乐。Esc 退出。

如果输出声部创建失败，终端会给出错误码，标题显示 `No output`。此时仍能看到事件名，但听不到声音。有输出设备时，如果某个音频文件缺失或无法解码，程序会报告文件路径并退出。

## 本章整体回顾

```mermaid
flowchart TD
    A["启动时读取 MP3 和 WAV"] --> B["Media Foundation 解码为 PCM"]
    B --> C["音乐声部循环播放"]
    B --> D["四组音效声部等待触发"]
    E["GLFW 输入与计时"] --> F["游戏更新和碰撞检测"]
    F -->|普通砖、坚固砖、拾取、挡板| D
    F --> G["OpenGL 绘制并后期处理"]
    C --> H["XAudio2 混合并输出"]
    D --> H
```

**同一个事件可以同时改变画面和声音。** 球撞到坚固砖，应用设置晃动时间并触发撞击声。图形驱动按 OpenGL 规范执行绘制命令，GLFW 负责窗口、输入与交换缓冲。声音由音频引擎独立播放，不必等这一帧画完。

下一节：[渲染文本](14_render_text.md)。
