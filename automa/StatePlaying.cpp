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
#include <string>
#ifndef NONET
#include "NetServer.h"
#endif
#include "StatePlaying.h"
#include "AutomaMainLoop.h"
#include "ControlsArray.h"
#include "OriginalPresentation.h"
#include "OriginalSound.h"

#ifndef NONET
int StatePlaying::setupConnection(InputState *is) {
  std::string clinumb = "";
  int nclients = 0;
  SDL_Keycode ch;
  
  /* first, delete the screen... */
  SDL_Rect r;
  r.x = r.y = 0;
  r.h = background->height();
  r.w = background->width();
  background->blit(0, screen, &r);
  presentScreen();
  /* now, ask for the port to listen on */
  char msg[100];
  std::string ports = "";
  int port;
  sprintf(msg, "What port to listen on? [%d]", SERVER_PORT);
  cga->printRow(screen, 0, msg);
  presentScreen();
  while ( (ch = getKeyPressed(is)) != SDLK_RETURN ) {
    if (ch == SDLK_ESCAPE) return -1;
    if ( ch == SDLK_BACKSPACE ) {
      ports = deleteOneChar(ports); // should be backspace...
      cga->printRow(screen, 1, "                 ", background);
    } else {
      char w[2];
      w[0] = (char)ch;
      w[1] = 0;
      ports = ports + w;
    }
    cga->printRow(screen, 1, ports.c_str(), background);
    presentScreen();
  }
  port = atoi(ports.c_str());
  if ( !port )
    port = SERVER_PORT;

  cga->printRow(screen, 2, "How many clients to wait? [1]");
  presentScreen();
  while ( (ch = getKeyPressed(is)) != SDLK_RETURN ) {
    if (ch == SDLK_ESCAPE) return -1;
    if ( ch == SDLK_BACKSPACE ) {
      clinumb = deleteOneChar(clinumb); // should be backspace...
      cga->printRow(screen, 3, "                 ", background);
    } else {
      char w[2];
      w[0] = (char)ch;
      w[1] = 0;
      clinumb = clinumb + w;
    }
    cga->printRow(screen, 3, clinumb.c_str(), background);
    presentScreen();
  }
  nclients = atoi(clinumb.c_str());
  if ( !nclients )
    nclients = 1;
  
  int available = 0;
  for (int i = 0; i < configuration.left_nplayers; ++i)
    available += configuration.left_players[i] == PLAYER_COMPUTER;
  for (int i = 0; i < configuration.right_nplayers; ++i)
    available += configuration.right_players[i] == PLAYER_COMPUTER;
  if (nclients < 1 || nclients > available || port < 1 || port > 65535 ||
      nets->StartServer(port) < 0) {
    cga->printRow(screen, 4, "Cannot host with those settings", background);
    presentScreen();
    SDL_Delay(1000);
    return -1;
  }
  cga->printRow(screen, 4, "Server OK. Waiting for clients...",
		background);

  presentScreen();
  int remaining = nclients;
  do {
    remaining = nets->WaitClients(is, remaining);
    char msg[100];
    sprintf(msg, "  %d connection(s) to go  ", remaining);
    cga->printRow(screen, 5, msg, background);
    presentScreen();
  } while ( remaining > 0 );
  return remaining;
}

#endif

// executes one step of the game's main loop
// Returns NO_TRANSITION if the game continues, the next state otherwise
int StatePlaying::execute(InputState *is, unsigned int ticks,
			  unsigned int prevTicks, int firstTime)
{
  if (firstTime) {
#ifndef NONET
    remoteInputs = original::Inputs();
    if (nets && setupConnection(is) < 0) {
      delete nets;
      nets = NULL;
      return STATE_MENU;
    }
#endif
    prevDrawn = ticks;
    originalClock = 0;
#ifdef AUDIO
    clearOriginalAudio();
#endif
    originalMatch.reset(0, configuration.left_nplayers, configuration.right_nplayers,
                        configuration.winning_score,
                        100 * configuration.ballAmplify / DEFAULT_BALL_AMPLIFY);
    tl = new Team(-1);
    tr = new Team(1);
    b = new Ball(BALL_ORIG);

    for (int slot = 0; slot < original::MaxPlayers; ++slot) {
      if (!originalMatch.state.active[slot]) continue;
      const int side = slot % 2;
      const int *players = side ? configuration.right_players : configuration.left_players;
      Team *team = side ? tr : tl;
      team->addPlayerHuman("", side ? PL_TYPE_MALE_RIGHT : PL_TYPE_MALE_LEFT);
      bool computer = players[slot / 2] == PLAYER_COMPUTER;
#ifndef NONET
      computer = computer && !(nets && nets->isRemote(slot));
#endif
      originalMatch.state.computer[slot] = computer;
    }
  }

  if (is->getKeyState()[SDL_SCANCODE_ESCAPE]) {
#ifdef AUDIO
    clearOriginalAudio();
#endif
    return finishMatch();
  }

  updateOriginal(is, firstTime ? 0 : ticks - prevTicks);

  if ( originalMatch.state.finished || (ticks - prevDrawn) >
       (unsigned int) (FPS - (FPS / (configuration.frame_skip + 1)) ) ) {
    SDL_Rect r;
    r.x = r.y = 0;
    r.h = background->height();
    r.w = background->width();
    background->blit(0, screen, &r);
    tl->draw(screen, originalMatch.state.serving == 0);
    tr->draw(screen, originalMatch.state.serving == 1);
    b->draw();
#ifndef NONET
    if (nets) nets->SendSnapshot(originalMatch.state);
#endif
    presentScreen();
    prevDrawn = ticks;
  }
  
  return originalMatch.state.finished ? finishMatch() : NO_TRANSITION;
}

int StatePlaying::finishMatch() {
  delete tl;
  delete tr;
  delete b;
#ifndef NONET
  delete nets;
  nets = NULL;
#endif
  return STATE_MENU;
}

void StatePlaying::updateOriginal(InputState *is, unsigned int elapsed) {
  // Milliseconds * Hz retains the fractional tick instead of rounding 1000/Hz.
  // A long suspension is treated as a pause; ordinary late frames catch up fully.
  if (elapsed > 250) {
    elapsed = 0;
#ifdef AUDIO
    clearOriginalAudio();
#endif
  }
  originalClock += static_cast<unsigned long long>(elapsed) * configuration.originalHz;
  original::Inputs input;
#ifndef NONET
  if (nets) {
    int player;
    char command;
    while (nets->ReceiveCommand(&player, &command) == 0) {
      remoteInputs.left[player] = command & CNTRL_LEFT;
      remoteInputs.right[player] = command & CNTRL_RIGHT;
      remoteInputs.jump[player] = command & CNTRL_JUMP;
    }
    input = remoteInputs;
  }
#endif
  SDL_JoystickUpdate();
  for (int slot = 0; slot < original::MaxPlayers; ++slot) {
    if (!originalMatch.state.active[slot] || originalMatch.state.computer[slot]) continue;
#ifndef NONET
    if (nets && nets->isRemote(slot)) continue;
#endif
    const triple_t commands = controlsArray->getLocalCommands(is, slot);
    input.left[slot] = commands.left;
    input.right[slot] = commands.right;
    input.jump[slot] = commands.jump;
  }
  while (originalClock >= 1000) {
    originalClock -= 1000;
#ifdef AUDIO
    const auto &state = originalMatch.state;
    if (state.rallyTicks && !state.finished)
      playOriginalRallyTick(state.winner == state.serving, configuration.originalHz);
#endif
    originalMatch.step(input);
  }
  original::presentMatch(originalMatch.state, *tl, *tr, *b);
}
