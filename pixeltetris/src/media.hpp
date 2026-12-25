#pragma once
#include <SDL2/SDL.h>
#include <ft2build.h>
#include FT_FREETYPE_H
using TTF_Font = FT_FaceRec_;
TTF_Font *openFont(const char *path, int size);
SDL_Surface *renderText(TTF_Font *font, const char *text, SDL_Color color);
SDL_Surface *loadPNG(const char *path);
void closeFonts();
