#ifndef PLATFORM_H
#define PLATFORM_H

#include <SDL3/SDL.h>

typedef struct {
  SDL_Window *window;
  SDL_Renderer *renderer;
  SDL_Texture *texture;
} Platform;

void Platform_Init(Platform *plat, char const *title, int windowWidth,
                   int windowHeight, int textureWidth, int textureHeight);
void Platform_Cleanup(Platform *plat);
void Platform_Update(Platform *plat, void const *buffer, int pitch);
bool Platform_ProcessInput(uint8_t *keys);
#endif // PLATFORM_H
