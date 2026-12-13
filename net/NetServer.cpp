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

#include "NetServer.h"

int NetServer::StartServer(int port) {
  /* open the socket */
  mySock = SDLNet_UDP_Open((Uint16)port);
  if(!mySock) {
    fprintf(stderr, "SDLNet_UDP_Open: %s\n", SDLNet_GetError());
    return -1;
  }

  return 0;
}

int NetServer::playerFor(const IPaddress &address) const {
  for (int player = 0; player < MAX_PLAYERS; ++player)
    if (remote[player] && sameAddress(clients[player], address)) return player;
  return -1;
}

void NetServer::sendRegistration(int player) {
  net_register_t registration = {
    Uint8((player % 2 ? NET_TEAM_RIGHT : NET_TEAM_LEFT) | (player / 2)),
    Uint8(configuration.left_nplayers), Uint8(configuration.right_nplayers), NetworkVersion
  };
  memcpy(packetRegister->data, &registration, sizeof registration);
  packetRegister->len = sizeof registration;
  packetRegister->address = clients[player];
  SDLNet_UDP_Send(mySock, -1, packetRegister);
}

int NetServer::WaitClients(InputState *is, int nclients) {
  while (getKeyPressed(is, false) != SDLK_ESCAPE) {
    if (!SDLNet_UDP_Recv(mySock, packetCmd)) {
      SDL_Delay(10);
      continue;
    }

    if (packetCmd->len != sizeof(net_register_t)) continue;
    const auto &request = *reinterpret_cast<const net_register_t *>(packetCmd->data);
    if (request.version != NetworkVersion ||
        (request.id != NET_TEAM_LEFT && request.id != NET_TEAM_RIGHT)) continue;

    int player = playerFor(packetCmd->address);
    if (player >= 0) {
      sendRegistration(player);
      continue;
    }

    const int side = request.id == NET_TEAM_RIGHT;
    const int *players = side ? configuration.right_players : configuration.left_players;
    const int count = side ? configuration.right_nplayers : configuration.left_nplayers;
    for (int index = 0; index < count; ++index) {
      player = 2 * index + side;
      if (players[index] != PLAYER_COMPUTER || remote[player]) continue;
      remote[player] = true;
      clients[player] = packetCmd->address;
      sendRegistration(player);
      return nclients - 1;
    }
  }
  return -1;
}

int NetServer::SendSnapshot(const original::State &state) {
  net_game_snapshot_t snapshot = {};
  for (int player = 0; player < original::MaxPlayers; ++player) {
    const auto &source = state.player[player];
    SDLNet_Write16(source.x, &snapshot.players[player].x);
    SDLNet_Write16(source.y, &snapshot.players[player].y);
    SDLNet_Write16(source.animation, &snapshot.players[player].frame);
  }
  SDLNet_Write16(state.ballX, &snapshot.ball.x);
  SDLNet_Write16(state.ballY, &snapshot.ball.y);
  SDLNet_Write16(state.ballFrame, &snapshot.ball.frame);
  SDLNet_Write32(state.scores[0], snapshot.scores[0]);
  SDLNet_Write32(state.scores[1], snapshot.scores[1]);
  snapshot.serving = state.serving;
  snapshot.finished = state.finished;

  memcpy(packetSnap->data, &snapshot, sizeof snapshot);
  packetSnap->len = sizeof snapshot;
  for (int player = 0; player < MAX_PLAYERS; ++player) {
    if (remote[player]) {
      packetSnap->address = clients[player];
      SDLNet_UDP_Send(mySock, -1, packetSnap);
    }
  }
  return 0;
}

int NetServer::ReceiveCommand(int *player, char *cmd) {
  while (SDLNet_UDP_Recv(mySock, packetCmd)) {
    int slot = playerFor(packetCmd->address);
    if (slot < 0) continue;
    if (packetCmd->len == sizeof(net_register_t)) {
      const auto &request = *reinterpret_cast<const net_register_t *>(packetCmd->data);
      if (request.version == NetworkVersion) sendRegistration(slot);
      continue;
    }
    if (packetCmd->len != sizeof(net_command_t)) continue;
    const auto &command = *reinterpret_cast<const net_command_t *>(packetCmd->data);
    const int expected = (slot % 2 ? NET_TEAM_RIGHT : NET_TEAM_LEFT) | (slot / 2);
    if (command.id != expected) continue;
    *player = slot;
    *cmd = command.command;
    return 0;
  }
  return -1;
}

#endif
