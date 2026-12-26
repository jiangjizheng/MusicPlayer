#define SDL_MAIN_HANDLED

#include "music.h"
#include <windows.h>

int main(){
    SetConsoleOutputCP(CP_UTF8);  
    SetConsoleCP(CP_UTF8);

    std::string aaa = "test_beep.wav";
    music_player player(aaa);
    player.set_volume(100);
    player.start(music_player::PLAY_LOOP);

    std::cout << "音量递减测试开始" << std::endl;
    for(int i = 100; i >= 0; i--)
    {
        player.set_volume(i);
        SDL_Delay(100);
    }

    player.set_volume(100);

    std::cout << "暂停/恢复测试开始" << std::endl;
    SDL_Delay(1000);
    player.pause();
    SDL_Delay(5000);
    player.resume();

    std::cout << "重播测试开始" << std::endl;
    player.stop();
    SDL_Delay(3000);
    player.set_volume(100);
    player.start(aaa,music_player::PLAY_ONCE);
    
    std::cout << "所有测试结束" << std::endl;
    return 0;
}
