#ifndef GAV_IMAGE_LOADER_H
#define GAV_IMAGE_LOADER_H
#include <SDL.h>
// SDL_image when available; PNG/JPEG/BMP fallback for local builds otherwise.
SDL_Surface *GavLoadImage(const char *path);
#endif
