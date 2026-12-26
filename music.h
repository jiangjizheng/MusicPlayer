#include <iostream>
#include <string>
#include <stdexcept>
#include <cstdint>
#include <thread>
#include <chrono>

#include <SDL2/SDL.h>
#include <SDL2/SDL_mixer.h>
#include <boost/core/noncopyable.hpp>

// 编译 DLL 时定义 MUSIC_PLAYER_EXPORTS，客户端不定义
#ifdef MUSIC_PLAYER_EXPORTS
#  define MP_API __declspec(dllexport)
#else
#  define MP_API __declspec(dllimport)
#endif

class MP_API music_player : boost::noncopyable
{
private:
    std::string playing_file;                  // 当前播放的音乐文件
    bool        is_playing = false;            // 当前播放状态
    int         sample_rate;                   // 采样率
    uint16_t    format;                        // 采样格式
    int         channel;                       // 声道
    int         vol = 40;                      // 音量百分比
    std::string error;                         // 错误信息
    int         play_mode = 0;                 // 播放模式
    Mix_Music*  music = nullptr;               // 音乐对象

    static int to_sdl_volume(int percent);     

public:
    enum { PLAY_ONCE = 0, PLAY_LOOP = -1 };

    music_player(const std::string& path, int sample_rate = 44100, uint16_t format = MIX_DEFAULT_FORMAT, int channel = 2);
    ~music_player();

    music_player& start(int mode);
    music_player& start(const std::string& path, int mode);
    music_player& set_volume(int vol);
    music_player& update_volume();
    music_player& pause();
    music_player& resume();
    music_player& stop();

    std::string get_playing_file() const;
    bool        get_is_playing()   const;
    int         get_sample_rate()  const;
    uint16_t    get_format()       const;
    int         get_channel()      const;
    int         get_volume()       const;
    std::string get_error()        const;
    int         get_play_mode()    const;
};