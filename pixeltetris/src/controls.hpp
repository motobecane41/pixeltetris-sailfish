#pragma once
#include "inputmanager.hpp"
#include "texture.hpp"

struct Control {
    SDL_Rect bounds;
    Action action;
    bool pressed = false;
    SDL_FingerID pointer = 0;
    Uint32 repeatAt = 0;
};
