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

#ifndef NONET

#include "NetClient.h"
#include <cstring>

int NetClient::ConnectToServer(InputState *is, int *pl, int *pr, char team,
                               const char *hostname, int port) {
  if (port < 1 || port > 65535 ||
      SDLNet_ResolveHost(&ipaddress, hostname, port) == -1) return -1;
  mySock = SDLNet_UDP_Open(0);
  if (!mySock) return -1;

  const Uint8 side = static_cast<Uint8>(team);
  const net_register_t request = {side, 0, 0, NetworkVersion};
  for (Uint32 start = SDL_GetTicks(); SDL_GetTicks() - start < 10000;) {
    memcpy(packetRegister->data, &request, sizeof request);
    packetRegister->len = sizeof request;
    packetRegister->address = ipaddress;
    SDLNet_UDP_Send(mySock, -1, packetRegister);

    for (Uint32 sent = SDL_GetTicks(); SDL_GetTicks() - sent < 250;) {
      if (getKeyPressed(is, false) == SDLK_ESCAPE) return -1;
      if (!SDLNet_UDP_Recv(mySock, packetRegister)) {
        SDL_Delay(10);
        continue;
      }
      if (packetRegister->len != sizeof(net_register_t) ||
          !sameAddress(packetRegister->address, ipaddress)) continue;
      const auto &reply = *reinterpret_cast<const net_register_t *>(packetRegister->data);
      if (reply.version != NetworkVersion || (reply.id & 0xc0) != side ||
          reply.nplayers_l < 1 || reply.nplayers_l > MAX_PLAYERS / 2 ||
          reply.nplayers_r < 1 || reply.nplayers_r > MAX_PLAYERS / 2 ||
          (reply.id & 0x3f) >= (side == NET_TEAM_LEFT ? reply.nplayers_l : reply.nplayers_r))
        continue;
      _id = reply.id;
      *pl = reply.nplayers_l;
      *pr = reply.nplayers_r;
      return 0;
    }
  }
  return -1;
}

int NetClient::ReceiveSnapshot(original::State &state) {
  while (SDLNet_UDP_Recv(mySock, packetSnap)) {
    if (packetSnap->len != sizeof(net_game_snapshot_t) ||
        !sameAddress(packetSnap->address, ipaddress)) continue;
    const auto &snapshot = *reinterpret_cast<const net_game_snapshot_t *>(packetSnap->data);
    for (int player = 0; player < original::MaxPlayers; ++player) {
      const auto &source = snapshot.players[player];
      state.player[player].x = SDLNet_Read16(&source.x);
      state.player[player].y = SDLNet_Read16(&source.y);
      state.player[player].animation = SDLNet_Read16(&source.frame) % 4;
    }
    state.ballX = SDLNet_Read16(&snapshot.ball.x);
    state.ballY = SDLNet_Read16(&snapshot.ball.y);
    state.ballFrame = SDLNet_Read16(&snapshot.ball.frame) % 4;
    state.scores[0] = SDLNet_Read32(snapshot.scores[0]);
    state.scores[1] = SDLNet_Read32(snapshot.scores[1]);
    state.serving = snapshot.serving;
    state.finished = snapshot.finished != 0;
    return 0;
  }
  return -1;
}

int NetClient::SendCommand(char cmd) {
  const net_command_t command = {_id, static_cast<Uint8>(cmd)};
  memcpy(packetCmd->data, &command, sizeof command);
  packetCmd->len = sizeof command;
  packetCmd->address = ipaddress;
  return SDLNet_UDP_Send(mySock, -1, packetCmd) ? 0 : -1;
}

#endif // NONET
