#include "arcade_sdl.h"
#include "renderer.hpp"

#include <iostream> // For debugging

#include <SDL2/SDL.h>
#include "media.hpp"

#include "config.hpp"

/*
 * ====================================
 * Public methods start here
 * ====================================
 */

void Renderer::initialize (SDL_Window *window)
{
    #if defined(WIN32) || defined(_WIN32) || defined(__WIN32__) || defined(__NT__)
    mediumFont = openFont("../../assets/munro-small.ttf", 30);
    bigFont = openFont("../../assets/munro.ttf", 50);
    #else
    mediumFont = openFont("/usr/share/pixeltetris/assets/munro-small.ttf", 30);
    bigFont = openFont("/usr/share/pixeltetris/assets/munro.ttf", 50);
    #endif
    if (mediumFont == nullptr || bigFont == nullptr)
    {
        std::cerr << "Could not load font! SDL_ttf error: " << SDL_GetError() << '\n';
    }
    mSDLRenderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    scene = SDL_CreateTexture(mSDLRenderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, 640, 360);
    SDL_SetRenderTarget(mSDLRenderer, scene);
    clearScreen();
}

Renderer::~Renderer ()
{
    SDL_DestroyRenderer(mSDLRenderer);
    mSDLRenderer = nullptr;
}

void Renderer::beginScene()
{
    SDL_SetRenderTarget(mSDLRenderer, scene);
}

void Renderer::clearScreen ()
{
    beginScene();
    SDL_SetRenderDrawColor(mSDLRenderer, config::background_r_light, config::background_g_light, config::background_b_light, 0xFF);
    SDL_RenderClear(mSDLRenderer);
}

void Renderer::renderTexture (Texture *texture, int x, int y)
{
    texture->renderCentered(x, y);
}

namespace {
// Source rectangles in the game scene and their corresponding portrait touch areas.
struct Region { SDL_Rect src, dst; };
constexpr Region play[] = {
    {{234,0,176,360}, {80,116,200,412}},
    {{16,22,208,80}, {66,6,128,58}},
    {{416,22,128,112}, {200,0,92,81}},
    {{554,22,70,80}, {296,6,56,64}},
    {{420,136,200,44}, {20,64,125,27}},
    {{16,106,208,36}, {5,89,170,29}},
    {{16,142,208,36}, {185,89,170,29}},
    {{16,184,100,124}, {8,536,80,96}},
    {{124,184,100,124}, {94,536,80,96}},
    {{416,184,100,124}, {186,536,80,96}},
    {{524,184,100,124}, {272,536,80,96}}
};
constexpr Region menu[] = {{{160,0,320,360},{4,122,352,396}}};
constexpr Region options[] = {{{0,0,640,360},{0,219,360,202}}};
constexpr Region pauseMenu[] = {{{160,0,320,360},{4,122,352,396}}};

template<class F> void visitRegions(Renderer::Layout layout, F visit)
{
    switch (layout) {
        case Renderer::Layout::Play: for (auto r : play) visit(r); break;
        case Renderer::Layout::Options: visit(options[0]); break;
        case Renderer::Layout::Pause: visit(pauseMenu[0]); break;
        case Renderer::Layout::Menu: visit(menu[0]); break;
    }
}

struct View {
    int w,h;
    bool rotate;
    float scale;
    View(SDL_Renderer *renderer, bool portrait) {
        SDL_GetRendererOutputSize(renderer,&w,&h);
        rotate = (h>w) != portrait;
        if (rotate) std::swap(w,h);
        scale = portrait ? std::min(w/360.f,h/640.f) : std::min(w/640.f,h/360.f);
    }
};
}

void Renderer::updateScreen ()
{
    SDL_SetRenderTarget(mSDLRenderer, nullptr);
    View view(mSDLRenderer,portrait);
    SDL_SetRenderDrawColor(mSDLRenderer, config::background_r_light, config::background_g_light, config::background_b_light, 255);
    SDL_RenderClear(mSDLRenderer);
    auto draw = [&](Region region) {
        auto d = region.dst;
        float x = (d.x+d.w*.5f-(portrait?180:320))*view.scale;
        float y = (d.y+d.h*.5f-(portrait?320:180))*view.scale;
        int w = int(d.w*view.scale), h = int(d.h*view.scale);
        int angle = 0;
        if (view.rotate) {
            angle = portrait ? -90 : 90;
            std::swap(x,y);
            if (portrait) y = -y;
            else x = -x;
        }
        SDL_Rect dst{int((view.rotate?view.h:view.w)*.5f+x)-w/2,
                     int((view.rotate?view.w:view.h)*.5f+y)-h/2,w,h};
        SDL_RenderCopyEx(mSDLRenderer, scene, &region.src, &dst, angle, nullptr, SDL_FLIP_NONE);
    };
    if (portrait) visitRegions(layout,draw);
    else if(layout==Layout::Play) {
        // Leave the upper-left corner free without obscuring the reserve piece.
        draw({{0,0,640,22},{0,0,640,22}});
        draw({{16,22,208,80},{68,22,156,80}});
        draw({{224,22,416,80},{224,22,416,80}});
        draw({{0,102,640,258},{0,102,640,258}});
    } else draw({{0,0,640,360},{0,0,640,360}});
    arcade_draw_close(mSDLRenderer,view.w,view.h,view.rotate?(portrait?-1:1):0);
    SDL_RenderPresent(mSDLRenderer);
}

void Renderer::mapTouch(float u, float v, int &x, int &y, bool press)
{
    View view(mSDLRenderer,portrait);
    if (view.rotate) {
        std::swap(u,v);
        if (portrait) u = 1-u;
        else v = 1-v;
    }
    if (press && arcade_close_hit(view.w,view.h,u*view.w,v*view.h)) {
        x=y=-1;
        arcade_request_exit();
        return;
    }
    SDL_Point p{int((portrait?180:320)+(u-.5f)*view.w/view.scale),
                int((portrait?320:180)+(v-.5f)*view.h/view.scale)};
    // Resolve enlarged, overlapping game buttons by distance to their centres.
    static const int scale=arcade_option("ARCADE_TARGET",100,100,175);
    if (layout==Layout::Play) {
        int best=-1;
        for (const auto &region : play) {
            if (region.src.y != 184) continue;
            const auto &r=portrait ? region.dst : region.src;
            const int dx=p.x-r.x-r.w/2, dy=p.y-r.y-r.h/2;
            const int radius=arcade_scaled(32)*scale/100;
            if (std::abs(dx)*region.src.w>radius*r.w || std::abs(dy)*region.src.h>radius*r.h) continue;
            int distance=dx*dx+dy*dy;
            if (best>=0 && distance>=best) continue;
            best=distance;
            x=region.src.x+region.src.w/2;
            y=region.src.y+region.src.h/2;
        }
        if (best>=0) return;
    }
    if (!portrait) {
        x=p.x; y=p.y;
        if (layout==Layout::Play && y>=22 && y<102 && x<224)
            x=x<68 ? -1 : 16+(x-68)*208/156;
        return;
    }
    x=y=-1;
    visitRegions(layout,[&](Region r) {
        if (!SDL_PointInRect(&p,&r.dst)) return;
        x = r.src.x+(p.x-r.dst.x)*r.src.w/r.dst.w;
        y = r.src.y+(p.y-r.dst.y)*r.src.h/r.dst.h;
    });
}
