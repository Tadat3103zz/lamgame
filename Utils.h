#ifndef UTILS_H
#define UTILS_H

#include <SDL3/SDL.h>

bool col(SDL_FRect a, SDL_FRect b);
SDL_Texture* loadTextureTransparent(SDL_Renderer* renderer, const char* path, Uint8 r, Uint8 g, Uint8 b);
SDL_Texture* loadHeart(SDL_Renderer* ren);

#endif
