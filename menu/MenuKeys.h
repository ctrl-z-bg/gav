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

#ifndef __MENUKEYS_H__
#define __MENUKEYS_H__

#include <SDL.h>
#include "MenuItem.h"
#include "globals.h"

enum { PL1L, PL1R, PL1J, PL2L, PL2R, PL2J };

class MenuKeys: public Menu {
  int state;
  int _base;

public:
  MenuKeys(int base) : state(PL1L), _base(base) {}

  virtual int execute(InputState *is, std::stack<Menu *> &s) {
    SDL_Keycode key;
    while (is->popKeyPress(key)) {
      const cntrl_t actions[3] = {CNTRL_LEFT, CNTRL_RIGHT, CNTRL_JUMP};
      controlsArray->setControl(2*_base + state/3, actions[state%3], key);
      if (state == PL2J) {
        if (configuration.createConfigurationFile() == -1)
          fprintf(stderr, "Could not save key definitions\n");
        s.pop();
        state = PL1L;
        is->clearKeyPresses();
        return NO_TRANSITION;
      }
      ++state;
    }
    char prompt[64];
    const char *actions[3] = {"Left", "Right", "Jump"};
    sprintf(prompt, "Player %d %s: ", 2*_base + state/3 + 1, actions[state%3]);
    SDL_Rect rect = {30, 30, 0, 0};
    cga->printXY(screen, &rect, prompt);
    return NO_TRANSITION;
  }

};

#endif
