#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "SDL2/SDL.h"

/* Minimal backend reproducer: deliberately no LVGL, GUI, worker or messaging.
 * Run outside CTest with SDL_VIDEODRIVER=offscreen SDL_RENDER_DRIVER=opengl to
 * exercise the Ubuntu backend implicated by the saved LeakSanitizer report. */
int main(void)
{
    uint32_t pixels[64 * 64];
    for (unsigned i = 0; i < 64 * 64; ++i) pixels[i] = 0xff34483e;
    for (unsigned cycle = 0; cycle < 2; ++cycle) {
        int baseline = SDL_GetNumAllocations();
        assert(SDL_Init(SDL_INIT_VIDEO) == 0);
        SDL_Window *window = SDL_CreateWindow("SDL lifecycle", 0, 0, 64, 64, 0);
        assert(window);
        SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
        assert(renderer);
        SDL_RendererInfo info;
        assert(SDL_GetRendererInfo(renderer, &info) == 0);
        SDL_version version;
        SDL_GetVersion(&version);
        printf("SDL-only cycle=%u version=%u.%u.%u video=%s renderer=%s\n",
            cycle, version.major, version.minor, version.patch,
            SDL_GetCurrentVideoDriver(), info.name);
        SDL_Texture *texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB888,
            SDL_TEXTUREACCESS_STATIC, 64, 64);
        assert(texture);
        assert(SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND) == 0);
        for (unsigned frame = 0; frame < 3; ++frame) {
            assert(SDL_UpdateTexture(texture, NULL, pixels, 64 * 4) == 0);
            assert(SDL_RenderClear(renderer) == 0);
            assert(SDL_RenderCopy(renderer, texture, NULL, NULL) == 0);
            SDL_RenderPresent(renderer);
        }
        SDL_DestroyTexture(texture);
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        assert(SDL_WasInit(SDL_INIT_VIDEO) == 0);
        /* -1 means this SDL build has no allocation counter. External backend
         * allocations are checked by LSan on supported hosts, independently. */
        assert(SDL_GetNumAllocations() == baseline);
        printf("SDL-only released allocations=%d baseline=%d\n",
            SDL_GetNumAllocations(), baseline);
    }
    return 0;
}
