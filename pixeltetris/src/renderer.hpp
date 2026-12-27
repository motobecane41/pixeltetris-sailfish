#ifndef RENDERER_HPP
#define RENDERER_HPP

#include <string>

#include <SDL2/SDL.h>
#include "media.hpp"

#include "texture.hpp"

class Texture;

class Renderer
{  
public:
    void initialize (SDL_Window *window);
    ~Renderer ();

    void beginScene();
    void clearScreen ();
    void renderTexture (Texture *texture, int x, int y);
    enum class Layout { Menu, Play, Options, Pause };
    Layout layout = Layout::Menu;
    bool portrait = true;
    void updateScreen ();
    SDL_Texture *scene = nullptr;
    void mapTouch(float u, float v, int &x, int &y, bool press=true);
    SDL_Renderer *mSDLRenderer = nullptr;

    TTF_Font *mediumFont;
    TTF_Font *bigFont;
};

#endif // RENDERER_HPP