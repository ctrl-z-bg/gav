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

#ifndef _STATEPLAYING_H_
#define _STATEPLAYING_H_

#include "State.h"
#include "InputState.h"
#include "Team.h"
#include "Ball.h"
#include "OriginalMatch.h"
#ifndef NONET
#include "StateWithInput.h"
#endif

class StatePlaying : public State
#ifndef NONET
  , private StateWithInput
#endif
{
private:
  Team *tl, *tr; // team left and team right
  Ball *b;
  unsigned int prevDrawn;
  original::Match originalMatch;
  unsigned long long originalClock;
  int finishMatch();
#ifndef NONET
  int setupConnection(InputState *is);
  original::Inputs remoteInputs;
#endif
  void updateOriginal(InputState *, unsigned int elapsed);

public:
  StatePlaying() : prevDrawn(0), originalClock(0) {}

  virtual int execute(InputState *is, unsigned int ticks,
		      unsigned int prevTicks, int firstTime);
};

#endif // _STATEPLAYING_H_
