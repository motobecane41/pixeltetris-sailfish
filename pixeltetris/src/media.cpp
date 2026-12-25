#include "media.hpp"
#include <png.h>

static FT_Library library;

TTF_Font *openFont(const char *path, int size)
{
    FT_Face face;
    if ((!library && FT_Init_FreeType(&library)) ||
        FT_New_Face(library, path, 0, &face) || FT_Set_Pixel_Sizes(face, 0, size))
        return nullptr;
    return face;
}

void closeFonts()
{
    if (library) FT_Done_FreeType(library);
}

// The game's labels are single-line ASCII strings.
SDL_Surface *renderText(TTF_Font *font, const char *text, SDL_Color color)
{
    int width = 0;
    for (auto p = text; *p; ++p)
        if (!FT_Load_Char(font, *p, FT_LOAD_DEFAULT))
            width += font->glyph->advance.x >> 6;
    auto metrics = font->size->metrics;
    auto surface = SDL_CreateRGBSurfaceWithFormat(0, width, metrics.height >> 6, 32, SDL_PIXELFORMAT_RGBA32);
    if (!surface) return nullptr;
    int x = 0;
    for (auto p = text; *p; ++p) {
        if (FT_Load_Char(font, *p, FT_LOAD_RENDER)) continue;
        auto glyph = font->glyph;
        auto &bitmap = glyph->bitmap;
        for (unsigned j = 0; j < bitmap.rows; ++j) {
            int y = (metrics.ascender >> 6) - glyph->bitmap_top + j;
            if (y < 0 || y >= surface->h) continue;
            auto row = reinterpret_cast<Uint32 *>(static_cast<Uint8 *>(surface->pixels) + y * surface->pitch);
            for (unsigned i = 0; i < bitmap.width; ++i) {
                int col = x + glyph->bitmap_left + i;
                if (col >= 0 && col < width)
                    row[col] = SDL_MapRGBA(surface->format, color.r, color.g, color.b, bitmap.buffer[j*bitmap.pitch+i]);
            }
        }
        x += glyph->advance.x >> 6;
    }
    return surface;
}

SDL_Surface *loadPNG(const char *path)
{
    png_image image{};
    image.version = PNG_IMAGE_VERSION;
    if (!png_image_begin_read_from_file(&image, path)) return nullptr;
    image.format = PNG_FORMAT_RGBA;
    auto surface = SDL_CreateRGBSurfaceWithFormat(0, image.width, image.height, 32, SDL_PIXELFORMAT_RGBA32);
    if (surface && !png_image_finish_read(&image, nullptr, surface->pixels, surface->pitch, nullptr)) {
        SDL_FreeSurface(surface);
        surface = nullptr;
    }
    png_image_free(&image);
    return surface;
}
