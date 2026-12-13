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

#include <SDL.h>
#include "StateClient.h"
#include "AutomaMainLoop.h"
#include "OriginalPresentation.h"
#include "ControlsArray.h"
#ifndef NONET
#include "NetClient.h"
#endif //NONET

using namespace std;


int StateClient::setupConnection(InputState *is) {
#ifdef NONET
  (void)is;
#endif
#ifndef NONET
  bool configured = false;
  string saddress = "";
  SDL_Keycode ch;
  string ports = "";
  int port;
  char ti;

  while ( !configured ) {
    /* first, delete the screen... */
    SDL_Rect r;
    r.x = r.y = 0;
    r.h = background->height();
    r.w = background->width();
    background->blit(0, screen, &r);
    //SDL_BlitSurface(background, &r, screen, &r);
    presentScreen();
    
    /* now, ask for server address, port and team side */
    cga->printRow(screen, 0, "Please type server address");
    presentScreen();
    while ( (ch = getKeyPressed(is)) != SDLK_RETURN ) {
      if (ch == SDLK_ESCAPE) return STATE_MENU;
      if ( ch == SDLK_BACKSPACE ) {
	saddress = deleteOneChar(saddress); // should be backspace...
	cga->printRow(screen, 1, "                       ", background);
      } else {
	char w[2];
	w[0] = (char)ch;
	w[1] = 0;
	saddress = saddress + w;
      }
      cga->printRow(screen, 1, saddress.c_str(), background);
      presentScreen();
    }
    char msg[100];
    sprintf(msg, "Please type port number [%d]", SERVER_PORT);
    cga->printRow(screen, 2, msg);
    presentScreen();
    while ( (ch = getKeyPressed(is)) != SDLK_RETURN ) {
      if (ch == SDLK_ESCAPE) return STATE_MENU;
      if ( ch == SDLK_BACKSPACE ) {
	ports = deleteOneChar(ports); // should be backspace...
	cga->printRow(screen, 3, "                       ", background);
      } else {
	char w[2];
	w[0] = (char)ch;
	w[1] = 0;
	ports = ports + w;
      }
      cga->printRow(screen, 3, ports.c_str(), background);
      presentScreen();
    }
    port = atoi(ports.c_str());
    if ( !port )
      port = SERVER_PORT;
    string team = "";
    cga->printRow(screen, 4, "Left or right team? (l/r)");
    presentScreen();
    while ( (ch = getKeyPressed(is)) != SDLK_RETURN ) {
      if (ch == SDLK_ESCAPE) return STATE_MENU;
      if ( ch == SDLK_BACKSPACE ) {
	team = deleteOneChar(team); // should be backspace...
	cga->printRow(screen, 5, "                       ", background);
      } else {
	char w[2];
	w[0] = (char)ch;
	w[1] = 0;
	team = team + w;
      }
      cga->printRow(screen, 5, team.c_str(), background);
      presentScreen();
    }
    ti = (team == "l" || team == "L") ? NET_TEAM_LEFT : NET_TEAM_RIGHT;

    configured = true;
  }

  netc = new NetClient();
  cga->printRow(screen, 6, "connecting...");
  presentScreen();
  if ( netc->ConnectToServer(is, &_lp, &_rp, ti, saddress.c_str(),
			     port) == -1 ) {
    delete(netc);
    cga->printRow(screen, 7, "host unreachable");
    presentScreen();
    SDL_Delay(1000);
    netc = NULL;
    return(STATE_MENU);
  }
  cga->printRow(screen, 7, "connected. Waiting for other clients...");
  presentScreen();

#endif //!NONET
  return(0);
}

// executes one step of the game's main loop for a network client.
// before the game loop actually begins, connection must be set up
// Returns NO_TRANSITION if the game continues, the next state otherwise
int StateClient::execute(InputState *is, unsigned int ticks,
			  unsigned int, int firstTime)
{
#ifdef NONET
  (void)is;
  (void)ticks;
  (void)firstTime;
#endif
#ifndef NONET
  if ( firstTime ) {
    int ret = 0;
    if ( (ret = setupConnection(is)) )
      return(ret);

    prevDrawn = ticks;
    haveSnapshot = false;
    snapshot = original::State();
    tl = new Team(-1);
    tr = new Team(1);
    b = new Ball(BALL_ORIG);
    for (int index = 0; index < _lp; ++index)
      tl->addPlayerHuman("", PL_TYPE_MALE_LEFT);
    for (int index = 0; index < _rp; ++index)
      tr->addPlayerHuman("", PL_TYPE_MALE_RIGHT);
  }

  if (!is->getKeyState()[SDL_SCANCODE_ESCAPE]) {
    SDL_JoystickUpdate();
    const triple_t input = controlsArray->getLocalCommands(is, 0);
    netc->SendCommand((input.left ? CNTRL_LEFT : 0) |
                      (input.right ? CNTRL_RIGHT : 0) |
                      (input.jump ? CNTRL_JUMP : 0));

    while (netc->ReceiveSnapshot(snapshot) == 0)
      haveSnapshot = true;
    if (haveSnapshot && (snapshot.finished || (ticks - prevDrawn) >
        (unsigned int)(FPS - (FPS / (configuration.frame_skip + 1))))) {
      original::presentMatch(snapshot, *tl, *tr, *b);
      SDL_Rect rect = {0, 0, background->width(), background->height()};
      background->blit(0, screen, &rect);
      tl->draw(screen, snapshot.serving == 0);
      tr->draw(screen, snapshot.serving == 1);
      b->draw();
      presentScreen();
      prevDrawn = ticks;
    }
    if (!snapshot.finished) return NO_TRANSITION;
  }

  delete tl;
  delete tr;
  delete b;
  delete netc;
  netc = NULL;
  return STATE_MENU;
#else
  return NO_TRANSITION;
#endif
}
