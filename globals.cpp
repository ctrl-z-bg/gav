/* -*- C++ -*- */
/*
  GAV - Gpl Arcade Volleyball
  
  Copyright (C) 2002
  GAV team (http://sourceforge.net/projects/gav/)

  This program is free software; you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation; either version 2 of the License, or
  (at your option) any later version.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program; if not, write to the Free Software
  Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
*/

/* Global data */

#include "globals.h"

SDL_Surface *screen;
FrameSeq *background;

ScreenFont *cga, *cgaInv;

int screenFlags = 0;
SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;
static SDL_Texture *frameTexture = NULL;
static bool syncedFramePresented = false;

static void destroyRenderer() {
  if (renderer)
    SDL_DestroyRenderer(renderer);
  renderer = NULL;
  frameTexture = NULL;
}

void updateVideoMode() {
  if (!window) {
    window = SDL_CreateWindow("GPL Arcade Volleyball", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, configuration.resolution.x, configuration.resolution.y, screenFlags | SDL_WINDOW_RESIZABLE);
    if (!window) { fprintf(stderr, "SDL_CreateWindow: %s\n", SDL_GetError()); exit(1); }
    // Keep the surface path for drivers without an accelerated v-sync renderer.
    if (SDL_GetHintBoolean(SDL_HINT_RENDER_VSYNC, SDL_TRUE)) {
      renderer = SDL_CreateRenderer(window, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
      if (renderer) {
        SDL_RendererInfo info;
        if (SDL_GetRendererInfo(renderer, &info) != 0 ||
            !(info.flags & SDL_RENDERER_PRESENTVSYNC))
          destroyRenderer();
        else
          atexit(destroyRenderer);
      }
    }
  } else {
    if (SDL_SetWindowFullscreen(window, screenFlags & SDL_WINDOW_FULLSCREEN_DESKTOP) != 0) {
      fprintf(stderr, "SDL_SetWindowFullscreen: %s\n", SDL_GetError()); exit(1);
    }
    if (!(screenFlags & SDL_WINDOW_FULLSCREEN))
      SDL_SetWindowSize(window, configuration.resolution.x, configuration.resolution.y);
  }
  // Keep theme assets and all game coordinates at the configured canvas size.
  // SDL's fullscreen surface can be larger, even when a mode switch was requested.
  if (!screen || screen->w != configuration.resolution.x || screen->h != configuration.resolution.y) {
    SDL_FreeSurface(screen);
    screen = SDL_CreateRGBSurfaceWithFormat(0, configuration.resolution.x,
      configuration.resolution.y, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!screen) { fprintf(stderr, "SDL_CreateRGBSurface: %s\n", SDL_GetError()); exit(1); }
    SDL_SetSurfaceBlendMode(screen, SDL_BLENDMODE_NONE);
    if (renderer) {
      if (frameTexture)
        SDL_DestroyTexture(frameTexture);
      frameTexture = SDL_CreateTexture(renderer, screen->format->format,
        SDL_TEXTUREACCESS_STREAMING, screen->w, screen->h);
      if (!frameTexture)
        destroyRenderer();
    }
  }
}

bool takeSyncedFramePresented() {
  bool presented = syncedFramePresented;
  syncedFramePresented = false;
  return presented;
}

void presentScreen() {
  if (renderer) {
    if (SDL_UpdateTexture(frameTexture, NULL, screen->pixels, screen->pitch) != 0 ||
        SDL_RenderCopy(renderer, frameTexture, NULL, NULL) != 0) {
      fprintf(stderr, "Present screen: %s\n", SDL_GetError()); exit(1);
    }
    SDL_RenderPresent(renderer);
    syncedFramePresented = true;
    return;
  }

  // Fetch after every transition: SDL invalidates window surfaces on resize.
  SDL_Surface *display = SDL_GetWindowSurface(window);
  if (!display || SDL_BlitScaled(screen, NULL, display, NULL) != 0 ||
      SDL_UpdateWindowSurface(window) != 0) {
    fprintf(stderr, "Present screen: %s\n", SDL_GetError()); exit(1);
  }
}

MenuRoot *mroot;

ControlsArray *controlsArray = NULL;

#ifndef NONET
NetServer * nets = NULL;
NetClient * netc = NULL;
#endif

