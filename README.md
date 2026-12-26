# MusicPlayer

基于 SDL2_mixer 的 C++ 音频播放类，封装为 Windows 动态库（DLL），供其他程序调用。

## 特性

- **面向对象封装**：一个 `music_player` 类覆盖加载、播放、暂停、恢复、停止、调音量全流程
- **链式调用**：`start` / `set_volume` / `pause` / `resume` / `stop` 全部返回 `*this`，可以一行串起来
- **DLL 导出**：头文件声明 + 实现分离，客户端只依赖 `.h` + `.dll` + 导入库三件套
- **音量统一百分比**：对外 0~100，内部自动换算到 SDL 的 0~128（`MIX_MAX_VOLUME`）
- **禁止拷贝**：继承 `boost::noncopyable`，从根上杜绝误拷贝导致的重复释放
- **错误可见**：关键失败抛 `std::runtime_error`，`get_error()` 可取最近一次错误信息

## 目录结构

```
MusicPlayer/
├── music.h          # 类声明，客户端也包含它
├── music.cpp        # 类实现，编译为 music.dll
├── main.cpp         # 客户端示例 / 自测程序
├── test_beep.wav    # 测试音频（2 s / 440 Hz / 立体声）
├── .gitignore
└── README.md
```

## 依赖

| 库 | 版本 | 用途 |
|---|---|---|
| MinGW-w64 g++ | 16.1.0 | 编译器 |
| SDL2 | 2.30.11 | 音频子系统 |
| SDL2_mixer | 2.8.2 | 音频解码与播放 |
| boost | 1.92.0 | 仅用 `boost/core/noncopyable.hpp`，纯头文件，不需要链接 |

## 编译

> 下列路径是示例，按自己机器上的实际位置修改。

### 1. 编译 DLL

```bash
g++ -std=c++17 -Wall -shared -o music.dll music.cpp \
    -I D:/boost_1_92_0 \
    -I D:/SDL2/sdl_install/include \
    -L D:/SDL2/sdl_install/lib \
    -lSDL2_mixer -lSDL2 \
    -Wl,--out-implib,libmusic.dll.a
```

`music.cpp` 第一行的 `#define MUSIC_PLAYER_EXPORTS` 让 `MP_API` 展开为 `__declspec(dllexport)`，把类导出到 DLL。

### 2. 编译客户端

```bash
g++ -std=c++17 -g -o main.exe main.cpp \
    -I . \
    -I D:/boost_1_92_0 \
    -I D:/SDL2/sdl_install/include \
    -L . \
    -L D:/SDL2/sdl_install/lib \
    -lmusic -lSDL2_mixer -lSDL2
```

客户端**不定义** `MUSIC_PLAYER_EXPORTS`，`MP_API` 展开为 `__declspec(dllimport)`，从 DLL 导入。`-L .` 和 `-lmusic` 缺一不可，否则链接阶段会报 `undefined reference to __imp__ZN12music_player...`。

### 3. 运行时

`main.exe` 所在目录必须有：

- `music.dll`
- `SDL2.dll`
- `SDL2_mixer.dll`

缺任何一个，双击会直接报 `0xC0000135`（STATUS_DLL_NOT_FOUND）。

## 用法

```cpp
#include "music.h"

music_player player("test_beep.wav");   // 打开设备 + 加载文件
player.set_volume(80)                   // 音量 0~100
      .start(music_player::PLAY_LOOP);  // 循环播放

player.pause();                         // 暂停
player.resume();                        // 恢复
player.set_volume(30);                  // 随时调音量
player.stop();                          // 停止

// 不重新构造，直接换一首
player.start("another.wav", music_player::PLAY_ONCE);
```

## API

### 构造

```cpp
music_player(const std::string& path,
             int      sample_rate = 44100,
             uint16_t format      = MIX_DEFAULT_FORMAT,
             int      channel     = 2);
```

构造时立即打开音频设备并加载文件。任一环节失败抛 `std::runtime_error`。默认音量 40。

### 播放控制

全部返回 `music_player&`，支持链式调用。

| 方法 | 说明 |
|---|---|
| `start(int mode)` | 播放当前文件，`PLAY_ONCE` 单次 / `PLAY_LOOP` 循环 |
| `start(const std::string& path, int mode)` | 换文件并立即播放 |
| `set_volume(int vol)` | 设置音量 0~100，越界自动重置为 40 |
| `update_volume()` | 从 SDL 反向读回当前音量到内部状态 |
| `pause()` / `resume()` / `stop()` | 暂停 / 恢复 / 停止 |

### 状态查询

| 方法 | 返回 |
|---|---|
| `get_playing_file()` | 当前文件路径 |
| `get_is_playing()` | 是否处于播放状态 |
| `get_sample_rate()` | 采样率 |
| `get_format()` | 采样格式 |
| `get_channel()` | 声道数 |
| `get_volume()` | 当前音量 0~100 |
| `get_error()` | 最近一次错误信息 |
| `get_play_mode()` | 0 = 单次，-1 = 循环 |

## 设计说明

**音量为什么存百分比？**
对外接口用 0~100 更直观，SDL 内部量纲是 0~128。换算集中在 `to_sdl_volume()` 一个静态函数里，调用方永远不用关心 SDL 的取值。越界值会被夹到合法区间，不会把 SDL 喂进非法值。

**为什么继承 `boost::noncopyable` 而不是 `= delete`？**
类内持有裸指针 `Mix_Music*`，析构时 `Mix_FreeMusic`。一旦允许拷贝，两个对象指向同一块内存，析构时二次释放直接崩溃。`= delete` 也能禁拷贝，但 `noncopyable` 是指名道姓的语义表达，报错信息也更明确。

**为什么做成 DLL 而不是静态库？**
接口稳定后，客户端只需要 `.h` + `.dll` + 导入库三件套。改实现、修 bug、换音频后端，客户端一行都不用重编。

**为什么构造里 `Mix_OpenAudio` 之后 sleep 100 ms？**
部分声卡在设备刚打开时还没稳定，立刻 `Mix_LoadMUS` 偶发加载失败。加一个短延迟绕开这个时序窗口。

## 已知限制

- 仅支持 Windows（`__declspec` 是 MSVC / MinGW 专有扩展）
- 构造时有约 0.1 s 的启动延迟（见上方 sleep）
- 每次换文件都重新 `Mix_LoadMUS`，未做已加载音乐缓存
- 未处理播放结束事件（`Mix_GetMusicHookData` / `Mix_HookMusicFinished`）

## 测试程序说明

`main.cpp` 是一个自测程序，按顺序验证三条路径：

1. **音量递减**：100 → 0，每档间隔 100 ms，验证 `set_volume` 连续调用不崩
2. **暂停 / 恢复**：暂停 5 s 后恢复，验证 `Mix_PauseMusic` / `Mix_ResumeMusic`
3. **停止后重播**：`stop()` 停 3 s，再用 `start(path, PLAY_ONCE)` 换文件播放

运行前确保 `test_beep.wav`、`music.dll`、`SDL2.dll`、`SDL2_mixer.dll` 都在当前目录。

## License

MIT
