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
MusicPlayer/
├── music.h          # 类声明，客户端也包含它
├── music.cpp        # 类实现，编译为 music.dll
├── main.cpp         # 客户端示例 / 自测程序
├── test_beep.wav    # 测试音频（2 s / 440 Hz / 立体声）
├── .gitignore
└── README.md

## 依赖

| 库 | 版本 | 用途 |
|---|---|---|
| MinGW-w64 g++ | 16.1.0 | 编译器 |
| SDL2 | 2.30.11 | 音频子系统 |
| SDL2_mixer | 2.8.2 | 音频解码与播放 |
| boost | 1.92.0 | 仅用 `boost/core/noncopyable.hpp`，纯头文件，不需要链接 |

## 编译

> 下列路径是示例，按自己机器上的实际位置修改。

1. 编译 DLL

g++ -std=c++17 -Wall -shared -o music.dll music.cpp \
    -I D:/boost_1_92_0 \
    -I D:/SDL2/sdl_install/include \
    -L D:/SDL2/sdl_install/lib \
    -lSDL2_mixer -lSDL2 \
    -Wl,--out-implib,libmusic.dll.a

2. 编译客户端

g++ -std=c++17 -g -o main.exe main.cpp \
    -I . \
    -I D:/boost_1_92_0 \
    -I D:/SDL2/sdl_install/include \
    -L . \
    -L D:/SDL2/sdl_install/lib \
    -lmusic -lSDL2_mixer -lSDL2
