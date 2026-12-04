#include <SDL_main.h>
#include <SDL_hints.h>
#include <windows.h>

extern "C" int SDL_main(int argc, char *argv[]);

int __stdcall wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
    // WinRT sends BackRequested for gamepad B. Claim it before SDL registers its view.
    SDL_SetHintWithPriority(SDL_HINT_WINRT_HANDLE_BACK_BUTTON, "1", SDL_HINT_OVERRIDE);
    return SDL_WinRTRunApp(SDL_main, nullptr);
}
