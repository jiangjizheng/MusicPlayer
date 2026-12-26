#define MUSIC_PLAYER_EXPORTS

#include "music.h"

int music_player::to_sdl_volume(int percent)
{
    if (percent < 0)   percent = 0;
    if (percent > 100) percent = 100;
    return percent * MIX_MAX_VOLUME / 100;
}

music_player::music_player(const std::string& path, int _sample_rate,uint16_t _format, int _channel)
                            : playing_file(path), sample_rate(_sample_rate),format(_format), channel(_channel)
{
    if (Mix_OpenAudio(sample_rate, format, channel, 4096) != 0) {
        std::string err = Mix_GetError();
        throw std::runtime_error("设备打开失败: " + err);
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    music = Mix_LoadMUS(path.c_str());
    if (!music) {
        std::string err = Mix_GetError();     
        Mix_CloseAudio();
        throw std::runtime_error("加载失败: " + err);
    }

    Mix_VolumeMusic(to_sdl_volume(vol));
}

music_player::~music_player()
{
    if (music) { Mix_HaltMusic(); Mix_FreeMusic(music); }
    Mix_CloseAudio();
}

music_player& music_player::start(int mode)
{
    Mix_PlayMusic(music, mode);
    play_mode  = mode;
    is_playing = true;
    return *this;
}

music_player& music_player::start(const std::string& path, int mode)
{
    Mix_Music* next = Mix_LoadMUS(path.c_str());
    if (!next) {
        error = Mix_GetError();
        throw std::runtime_error(error);
    }

    Mix_HaltMusic();
    if (music) { Mix_FreeMusic(music); music = nullptr; }

    music        = next;
    playing_file = path;
    play_mode    = mode;

    Mix_PlayMusic(music, mode);
    is_playing = true;
    return *this;
}

music_player& music_player::set_volume(int v)
{
    if (v < 0 || v > 100) { error = "invalid volume, set to 40"; v = 40; }
    vol = v;
    Mix_VolumeMusic(to_sdl_volume(vol));
    return *this;
}

music_player& music_player::update_volume()
{
    vol = Mix_VolumeMusic(-1) * 100 / MIX_MAX_VOLUME;
    return *this;
}

music_player& music_player::pause()  { Mix_PauseMusic();  is_playing = false; return *this; }
music_player& music_player::resume() { Mix_ResumeMusic(); is_playing = true;  return *this; }
music_player& music_player::stop()   { Mix_HaltMusic();   is_playing = false; return *this; }


std::string music_player::get_playing_file() const { return playing_file; }
bool        music_player::get_is_playing()   const { return is_playing; }
int         music_player::get_sample_rate()  const { return sample_rate; }
uint16_t    music_player::get_format()       const { return format; }
int         music_player::get_channel()      const { return channel; }
int         music_player::get_volume()       const { return vol; }
std::string music_player::get_error()        const { return error; }
int         music_player::get_play_mode()    const { return play_mode; }