#include <SDL_main.h>
#include <windows.h>

extern "C" int SDL_main(int argc, char *argv[]);

int __stdcall wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
    return SDL_WinRTRunApp(SDL_main, nullptr);
}
