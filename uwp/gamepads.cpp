#include "uwp_gamepads.h"
#include <SDL.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#ifdef _WIN32
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Gaming.Input.h>
#endif

namespace {
using Buttons = std::uint32_t;
constexpr Buttons bit(uwp_button b) { return Buttons(1) << b; }
std::array<Buttons,UWP_PAD_SLOTS> held{}, pressed{};
std::array<SDL_GameController*,UWP_PAD_SLOTS> controllers{};
const char* const names[] = {"Arriba","Abajo","Izquierda","Derecha","A","B","X","Y",
                             "LB","RB","Men\372","Vista","LT","RT","LS","RS"};

void sample(int slot, Buttons current) {
    pressed[slot] = current & ~held[slot];
    held[slot] = current;
}
Buttons sticks(double x, double y, double lt, double rt) {
    Buttons mask=0;
    if (x < -0.45) mask |= bit(PAD_LEFT);
    if (x >  0.45) mask |= bit(PAD_RIGHT);
    if (y < -0.45) mask |= bit(PAD_DOWN);
    if (y >  0.45) mask |= bit(PAD_UP);
    if (lt > 0.5) mask |= bit(PAD_LT);
    if (rt > 0.5) mask |= bit(PAD_RT);
    return mask;
}
#ifdef _WIN32
using namespace winrt::Windows::Gaming::Input;
std::array<Gamepad,UWP_PAD_SLOTS> gamepads{nullptr,nullptr,nullptr,nullptr};
bool native_present = false;

bool poll_native() {
    auto devices = Gamepad::Gamepads();
    for (int i=0; i<UWP_PAD_SLOTS; ++i) {
        uint32_t index;
        if (gamepads[i] && !devices.IndexOf(gamepads[i],index)) {
            gamepads[i]=nullptr;
            sample(i,0);
        }
    }
    for (const auto& pad : devices) {
        if (std::find(gamepads.begin(),gamepads.end(),pad)!=gamepads.end()) continue;
        auto slot=std::find(gamepads.begin(),gamepads.end(),nullptr);
        if (slot==gamepads.end()) break;
        *slot=pad;
    }
    if (!devices.Size()) return false;
    constexpr GamepadButtons native[] = {GamepadButtons::DPadUp,GamepadButtons::DPadDown,
        GamepadButtons::DPadLeft,GamepadButtons::DPadRight,GamepadButtons::A,GamepadButtons::B,
        GamepadButtons::X,GamepadButtons::Y,GamepadButtons::LeftShoulder,GamepadButtons::RightShoulder,
        GamepadButtons::Menu,GamepadButtons::View,GamepadButtons::None,GamepadButtons::None,
        GamepadButtons::LeftThumbstick,GamepadButtons::RightThumbstick};
    for (int i=0;i<UWP_PAD_SLOTS;++i) {
        Buttons mask=0;
        if (gamepads[i]) {
            auto r=gamepads[i].GetCurrentReading();
            mask=sticks(r.LeftThumbstickX,r.LeftThumbstickY,r.LeftTrigger,r.RightTrigger);
            for (int b=0;b<PAD_BUTTON_COUNT;++b)
                if ((r.Buttons & native[b]) != GamepadButtons::None) mask |= Buttons(1)<<b;
        }
        sample(i,mask);
    }
    return true;
}
#endif
void poll_sdl() {
    for (int i=0;i<UWP_PAD_SLOTS;++i) {
        if (controllers[i] && !SDL_GameControllerGetAttached(controllers[i])) {
            SDL_GameControllerClose(controllers[i]); controllers[i]=nullptr; sample(i,0);
        }
    }
    const int count=SDL_NumJoysticks();
    for(int d=0;d<count;++d) {
        if(!SDL_IsGameController(d)) continue;
        const auto id=SDL_JoystickGetDeviceInstanceID(d);
        if(std::any_of(controllers.begin(),controllers.end(),[id](auto p) {
            return p && SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(p))==id;
        })) continue;
        auto slot=std::find(controllers.begin(),controllers.end(),nullptr);
        if(slot==controllers.end()) break;
        *slot=SDL_GameControllerOpen(d);
    }
    constexpr SDL_GameControllerButton buttons[]={SDL_CONTROLLER_BUTTON_DPAD_UP,SDL_CONTROLLER_BUTTON_DPAD_DOWN,
        SDL_CONTROLLER_BUTTON_DPAD_LEFT,SDL_CONTROLLER_BUTTON_DPAD_RIGHT,SDL_CONTROLLER_BUTTON_A,SDL_CONTROLLER_BUTTON_B,
        SDL_CONTROLLER_BUTTON_X,SDL_CONTROLLER_BUTTON_Y,SDL_CONTROLLER_BUTTON_LEFTSHOULDER,SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,
        SDL_CONTROLLER_BUTTON_START,SDL_CONTROLLER_BUTTON_BACK,SDL_CONTROLLER_BUTTON_INVALID,SDL_CONTROLLER_BUTTON_INVALID,
        SDL_CONTROLLER_BUTTON_LEFTSTICK,SDL_CONTROLLER_BUTTON_RIGHTSTICK};
    SDL_GameControllerUpdate();
    for(int i=0;i<UWP_PAD_SLOTS;++i) {
        Buttons mask=0;
        if(auto p=controllers[i]) {
            auto axis=[p](SDL_GameControllerAxis a){return SDL_GameControllerGetAxis(p,a)/32768.0;};
            mask=sticks(axis(SDL_CONTROLLER_AXIS_LEFTX),-axis(SDL_CONTROLLER_AXIS_LEFTY),
                        axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT),axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT));
            for(int b=0;b<PAD_BUTTON_COUNT;++b)
                if(buttons[b]!=SDL_CONTROLLER_BUTTON_INVALID && SDL_GameControllerGetButton(p,buttons[b]))
                    mask |= Buttons(1)<<b;
        }
        sample(i,mask);
    }
}
}

void uwp_pads_poll() {
#ifdef _WIN32
    try {
        if(poll_native()) { native_present=true; return; }
    } catch (const winrt::hresult_error&) { /* SDL can also supply mapped PC controllers. */ }
    if(native_present) { held.fill(0); native_present=false; }
#endif
    poll_sdl();
}
uint32_t uwp_pad_held(int slot) { return held[slot]; }
uint32_t uwp_pad_pressed(int slot) { return pressed[slot]; }
const char* uwp_pad_keyname(int code) {
    static char label[24];
    int key=code-UWP_PAD_KEY_BASE;
    if(key<0 || key>=int(UWP_PAD_SLOTS)*PAD_BUTTON_COUNT) return nullptr;
    std::snprintf(label,sizeof label,"J%d %s",1+key/PAD_BUTTON_COUNT,names[key%PAD_BUTTON_COUNT]);
    return label;
}
void uwp_pads_close() {
    for(auto& p:controllers) { if(p) SDL_GameControllerClose(p); p=nullptr; }
#ifdef _WIN32
    gamepads.fill(nullptr); native_present=false;
#endif
    held.fill(0); pressed.fill(0);
}
