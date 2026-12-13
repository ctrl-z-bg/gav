#include "OriginalPresentation.h"
#include "Ball.h"
#include "Team.h"

void original::presentMatch(const State &state, Team &left, Team &right, Ball &ball) {
  const float sx = configuration.SCREEN_WIDTH / 320.0f;
  const float sy = configuration.SCREEN_HEIGHT / 200.0f;
  Team *teams[] = {&left, &right};
  for (int side = 0; side < 2; ++side) {
    teams[side]->setScore(state.scores[side]);
    const auto players = teams[side]->players();
    for (size_t index = 0; index < players.size(); ++index) {
      Player *player = players[index];
      const PlayerState &source = state.player[2 * index + side];
      player->presentOriginal(int((source.x + 18.5f) * sx - player->width() / 2.0f),
                              player->GROUND_LEVEL() + int((themePlayerY(source) - 173) * sy),
                              source.animation);
    }
  }
  ball.presentOriginal(int((state.ballX + 14) * sx - ball.radius()),
                       int((state.ballY + 11) * sy - ball.height() / 2.0f), state.ballFrame);
}
