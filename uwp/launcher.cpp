#include "library.hpp"
#include <SDL.h>
#include <zlib.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <future>
#include <memory>
#include <vector>

extern "C" SDL_Window* window;
extern "C" int openpackfile(const char*, const char*);
extern "C" int closepackfile(int);
namespace {
constexpr SDL_Color ink{13,19,27,255}, card{28,39,52,255}, soft{166,184,192,255},
                    white{240,246,240,255}, lime{193,240,91,255}, edge{52,70,80,255};
constexpr unsigned char atlas[] = {
#include "atlas.inc"
};
constexpr int widths[] = {
#include "font/widths.inc"
};

struct Screen {
    SDL_Renderer* r;
    SDL_Texture* cover = nullptr;
    SDL_Texture* font = nullptr;
    ~Screen() { SDL_DestroyTexture(cover); SDL_DestroyTexture(font); SDL_DestroyRenderer(r); }
    bool init() {
        if (!r || SDL_RenderSetLogicalSize(r, 1280, 720) != 0) return false;
        std::vector<unsigned char> alpha(640 * 616);
        uLongf size = static_cast<uLongf>(alpha.size());
        if (uncompress(alpha.data(), &size, atlas, sizeof(atlas)) != Z_OK || size != alpha.size()) return false;
        auto surface = SDL_CreateRGBSurfaceWithFormat(0, 640, 616, 32, SDL_PIXELFORMAT_RGBA32);
        if (!surface) return false;
        for (int y = 0; y < 616; ++y) {
            auto row = static_cast<Uint32*>(surface->pixels) + y * surface->pitch / 4;
            for (int x = 0; x < 640; ++x)
                row[x] = SDL_MapRGBA(surface->format, 255, 255, 255, alpha[y*640+x]);
        }
        font = SDL_CreateTextureFromSurface(r, surface);
        SDL_FreeSurface(surface);
        return font != nullptr;
    }
    void color(SDL_Color c) { SDL_SetRenderDrawColor(r,c.r,c.g,c.b,255); }
    void box(int x, int y, int w, int h, SDL_Color c) {
        SDL_Rect rect{x,y,w,h}; color(c); SDL_RenderFillRect(r,&rect);
    }
    void text(const std::string& s, int x, int y, int px, SDL_Color c, int limit=1160) {
        SDL_SetTextureColorMod(font,c.r,c.g,c.b);
        std::vector<int> glyphs;
        int total = 0;
        for (size_t i=0; i<s.size();) {
            unsigned code = static_cast<unsigned char>(s[i++]);
            if (code >= 128) {
                unsigned count = code < 224 ? 1 : code < 240 ? 2 : 3;
                code &= 0x7f >> (count+1);
                while (count-- && i<s.size()) code = (code<<6) | (static_cast<unsigned char>(s[i++]) & 63);
            }
            int g = (code>=32 && code<=255 ? code : '?') - 32;
            int advance = (widths[g] * px + 16)/32;
            if (total + advance > limit) {
                const int dot = '.'-32, dw = (widths[dot]*px+16)/32;
                while (!glyphs.empty() && total+3*dw>limit) {
                    total -= (widths[glyphs.back()]*px+16)/32; glyphs.pop_back();
                }
                glyphs.insert(glyphs.end(),3,dot); break;
            }
            total += advance; glyphs.push_back(g);
        }
        for (int g : glyphs) {
            SDL_Rect src{(g%16)*40,(g/16)*44,40,44}, dst{x,y,40*px/32,44*px/32};
            SDL_RenderCopy(r,font,&src,&dst); x += (widths[g]*px+16)/32;
        }
    }
    void artwork(const std::string& name, SDL_Rect panel) {
        SDL_RenderSetClipRect(r,&panel);
        box(panel.x,panel.y,panel.w,panel.h,{22,26,47,255});
        if(cover) {
            int w,h; SDL_QueryTexture(cover,nullptr,nullptr,&w,&h);
            double scale=std::min(double(panel.w)/w,double(panel.h)/h);
            SDL_Rect dst{0,0,int(w*scale),int(h*scale)};
            dst.x=panel.x+(panel.w-dst.w)/2; dst.y=panel.y+(panel.h-dst.h)/2;
            SDL_RenderCopy(r,cover,nullptr,&dst);
        } else {
            unsigned seed=83; for(unsigned char c:name) seed=seed*33+c;
            SDL_Color sun=seed%2 ? SDL_Color{251,155,111,255} : SDL_Color{247,203,117,255};
            const int horizon=panel.y+panel.h*2/3, cx=panel.x+panel.w*2/3;
            for(int dy=-58;dy<=58;++dy) {
                if(dy>4 && dy%9<3) continue;
                int dx=int(std::sqrt(58*58-dy*dy));
                color(sun); SDL_RenderDrawLine(r,cx-dx,horizon-41+dy,cx+dx,horizon-41+dy);
            }
            for(int layer=0;layer<2;++layer) {
                for(int x=panel.x-5;x<panel.x+panel.w;) {
                    seed=1664525*seed+1013904223;
                    int w=12+int((seed>>16)%24), h=8+int((seed>>8)%(layer?73:53));
                    box(x,horizon-h,w,h,layer ? SDL_Color{30,47,62,255} : SDL_Color{69,72,92,255});
                    if(layer && w>19) for(int y=horizon-h+8;y<horizon-3;y+=11)
                        box(x+6,y,4,3,{103,133,132,255});
                    x+=w+2;
                }
            }
            box(panel.x,horizon,panel.w,panel.y+panel.h-horizon,{21,38,48,255});
            color({57,91,91,255});
            for(int dx=-1200;dx<=1200;dx+=70)
                SDL_RenderDrawLine(r,cx+dx/8,horizon,cx+dx,panel.y+panel.h);
            for(int d: {2,6,13,24,40,64,95})
                SDL_RenderDrawLine(r,panel.x,horizon+d,panel.x+panel.w,horizon+d);
        }
        SDL_RenderSetClipRect(r,nullptr);
    }
    void emblem(int x,int y,int size,SDL_Color c) {
        // Three ascending cabinet stripes, also used in the selection artwork.
        color(c);
        for(int bar=0;bar<3;++bar)
            for(int row=0;row<size;++row)
                SDL_RenderDrawLine(r,x+bar*size+size-row/2,y+row,
                                   x+bar*size+size*3/2-row/2,y+row);
    }
};
enum class Action { none,up,down,accept,source,refresh,back };
struct Pads {
    std::vector<SDL_GameController*> pads;
    ~Pads() { for(auto p:pads) SDL_GameControllerClose(p); }
    void add(int device) {
        if(!SDL_IsGameController(device)) return;
        auto p=SDL_GameControllerOpen(device);
        if(!p) return;
        if(std::find(pads.begin(),pads.end(),p)==pads.end()) pads.push_back(p);
        else SDL_GameControllerClose(p);
    }
    void remove(SDL_JoystickID id) {
        for(auto it=pads.begin();it!=pads.end();++it)
            if(SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(*it))==id) {
                SDL_GameControllerClose(*it); pads.erase(it); break;
            }
    }
};
Action key(SDL_Keycode k) {
    switch(k) {
        case SDLK_UP:return Action::up; case SDLK_DOWN:return Action::down;
        case SDLK_RETURN: case SDLK_SPACE:return Action::accept;
        case SDLK_x: case SDLK_TAB:return Action::source;
        case SDLK_y: case SDLK_F5:return Action::refresh;
        case SDLK_ESCAPE: case SDLK_BACKSPACE:return Action::back;
        default:return Action::none;
    }
}
Action button(Uint8 b) {
    switch(b) {
        case SDL_CONTROLLER_BUTTON_DPAD_UP:return Action::up;
        case SDL_CONTROLLER_BUTTON_DPAD_DOWN:return Action::down;
        case SDL_CONTROLLER_BUTTON_A:return Action::accept;
        case SDL_CONTROLLER_BUTTON_B:return Action::back;
        case SDL_CONTROLLER_BUTTON_X:return Action::source;
        case SDL_CONTROLLER_BUTTON_Y:return Action::refresh;
        default:return Action::none;
    }
}

void draw(Screen& s, const std::vector<Game>& games,int cursor,bool usb,
          const std::string& status,bool error,bool busy)
{
    s.color(ink); SDL_RenderClear(s.r);
    s.emblem(59,50,16,lime); s.text("OpenBOR",128,38,33,white);
    s.text("ARCADE  /  BIBLIOTECA",954,52,16,soft);
    s.box(64,103,1152,2,edge);
    s.text(usb ? "Importar do USB" : "Meus jogos",62,127,49,white);
    s.text(std::to_string(games.size()) + (games.size()==1 ? " jogo" : " jogos"),66,204,19,soft);
    const int first=std::max(0,cursor-3);
    if (games.empty()) {
        s.box(64,254,660,260,card);
        s.text(busy ? "Carregando..." : usb ? "Nenhum PAK no USB" : "Biblioteca vazia",92,286,31,white);
        s.text(usb ? "Coloque os arquivos na pasta Paks do USB." : "Importe seus arquivos .pak pelo USB",92,367,23,soft,596);
        s.text(usb ? "Depois, pressione Y para atualizar." : "ou envie para LocalState/Paks pelo Device Portal.",92,407,21,soft,596);
    }
    for(int i=first;i<static_cast<int>(games.size()) && i<first+4;++i) {
        bool focus=i==cursor; int y=252+(i-first)*75;
        s.box(64,y,660,64,focus ? lime : card);
        std::string name=games[i].name.substr(0,games[i].name.size()-4);
        s.text(name,88,y+11,27,focus ? ink : white,575);
        if(focus) s.text(">",674,y+10,27,ink);
    }
    std::string title=games.empty() ? "OpenBOR Arcade" : games[cursor].name.substr(0,games[cursor].name.size()-4);
    s.artwork(title,{750,252,466,210});
    s.box(750,462,466,79,{29,44,51,255});
    s.text(usb ? "UNIDADE EXTERNA" : "ARCADE",768,469,14,lime);
    s.text(title,768,492,25,white,430);
    s.text(status,65,563,21,error ? SDL_Color{255,164,136,255} : soft,1150);
    s.box(64,620,1152,2,edge);
    auto prompt=[&](int x,const char* b,const char* label,SDL_Color col) {
        s.box(x,646,34,34,col); s.text(b,x+8,647,22,ink); s.text(label,x+46,646,22,white);
    };
    prompt(64,"A",usb ? "Importar" : "Jogar",lime);
    prompt(306,"X",usb ? "Meus jogos" : "Abrir USB",{131,192,235,255});
    prompt(625,"Y","Atualizar",{242,200,112,255});
    SDL_RenderPresent(s.r);
}

std::string engine_name(const std::string& name) {
    if (name.size()<=68 && name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -_().[]") == std::string::npos)
        return name;
    // Stable ASCII save key, even for long names or filenames outside the CRT codepage.
    std::uint64_t hash=14695981039346656037ULL;
    for(unsigned char c:name) { hash ^= c; hash *= 1099511628211ULL; }
    char key[40]; std::snprintf(key,sizeof(key),"openbor-%016llx.pak",static_cast<unsigned long long>(hash));
    return key;
}
}

extern "C" int uwp_choose_game(const char* legacy,char* pack,size_t capacity)
{
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY,"linear");
    window=SDL_CreateWindow("OpenBOR",SDL_WINDOWPOS_UNDEFINED,SDL_WINDOWPOS_UNDEFINED,1280,720,SDL_WINDOW_FULLSCREEN_DESKTOP);
    if(!window) return 0;
    auto renderer=SDL_CreateRenderer(window,-1,SDL_RENDERER_PRESENTVSYNC);
    if(!renderer) renderer=SDL_CreateRenderer(window,-1,0);
    Screen screen{renderer};
    if(!screen.init()) return 0;
    SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER);
    Pads pads;
    for(int i=0;i<SDL_NumJoysticks();++i) pads.add(i);
    bool usb=false,error=false,preparing=false;
    int cursor=0,axis=0;
    std::vector<Game> games;
    std::string status;
    std::wstring preferred;
    std::future<LibraryResult> job;
    auto scan=[&]() {
        games.clear(); cursor=0; error=false; preparing=false;
        status=usb ? "Procurando arquivos .pak no USB..." : "Lendo a biblioteca...";
        job=std::async(std::launch::async,scan_games,usb,std::string(legacy));
    };
    std::future<Cover> preview;
    std::wstring requested, displayed, candidate;
    Uint32 focused=0;
    scan();
    for(;;) {
        if(job.valid() && job.wait_for(std::chrono::seconds(0))==std::future_status::ready) {
            auto result=job.get(); status=result.message; error=result.error;
            if(!preparing) {
                games=std::move(result.games);
                for(size_t i=0;i<games.size();++i) if(games[i].path==preferred) cursor=static_cast<int>(i);
                preferred.clear();
            } else if(!error && usb) {
                preferred=result.selected; usb=false; scan();
            } else if(result.ready) {
                select_local_game(result.selected);
                auto keyname=engine_name(games[cursor].name);
                if(keyname.size()>=capacity) return 0;
                std::memcpy(pack,keyname.c_str(),keyname.size()+1);
                int fd=openpackfile("data/models.txt",pack);
                if(fd>=0) { closepackfile(fd); return 1; }
                error=true; status="O motor não conseguiu ler data/models.txt deste PAK.";
            }
        }
        std::wstring desired=(!usb && !games.empty()) ? games[cursor].path : L"";
        if(candidate!=desired) {
            candidate=desired; focused=SDL_GetTicks();
            SDL_DestroyTexture(screen.cover); screen.cover=nullptr; displayed.clear();
        }
        if(preview.valid() && preview.wait_for(std::chrono::seconds(0))==std::future_status::ready) {
            auto cover=preview.get();
            if(requested==candidate) {
                displayed=candidate;
                if(!cover.pixels.empty()) {
                    screen.cover=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STATIC,cover.width,cover.height);
                    if(screen.cover) SDL_UpdateTexture(screen.cover,nullptr,cover.pixels.data(),cover.width*4);
                }
            }
        }
        if(!preview.valid() && displayed!=candidate && !candidate.empty() && SDL_GetTicks()-focused>160) {
            requested=candidate; preview=std::async(std::launch::async,load_cover,requested);
        }
        draw(screen,games,cursor,usb,status,error,job.valid());
        SDL_Event event;
        if(!SDL_WaitEventTimeout(&event,45)) continue;
        do {
            Action a=Action::none;
            if(event.type==SDL_QUIT) return 0;
            if(event.type==SDL_CONTROLLERDEVICEADDED) pads.add(event.cdevice.which);
            if(event.type==SDL_CONTROLLERDEVICEREMOVED) pads.remove(event.cdevice.which);
            if(event.type==SDL_KEYDOWN && (!event.key.repeat || event.key.keysym.sym==SDLK_UP || event.key.keysym.sym==SDLK_DOWN))
                a=key(event.key.keysym.sym);
            if(event.type==SDL_CONTROLLERBUTTONDOWN) a=button(event.cbutton.button);
            if(event.type==SDL_CONTROLLERAXISMOTION && event.caxis.axis==SDL_CONTROLLER_AXIS_LEFTY) {
                int next=event.caxis.value < -18000 ? -1 : event.caxis.value > 18000 ? 1 : 0;
                if(next!=axis && next) a=next<0 ? Action::up : Action::down;
                axis=next;
            }
            if(job.valid()) continue;
            if(a==Action::back && !usb) return 0;
            if(a==Action::source || (a==Action::back && usb)) { usb=!usb; scan(); }
            else if(a==Action::refresh) {
                if(!games.empty()) preferred=games[cursor].path;
                scan();
            } else if(!games.empty()) {
                if(a==Action::up || a==Action::down) {
                    cursor=std::clamp(cursor+(a==Action::up?-1:1),0,static_cast<int>(games.size())-1);
                    status.clear(); error=false;
                }
                if(a==Action::accept) {
                    status=usb ? "Copiando e verificando o PAK..." : "Verificando o PAK...";
                    error=false; preparing=true;
                    job=std::async(std::launch::async,prepare_game,games[cursor],usb);
                }
            }
        } while(SDL_PollEvent(&event));
    }
}
