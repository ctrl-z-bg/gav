#ifndef GAV_ORIGINAL_PRESENTATION_H
#define GAV_ORIGINAL_PRESENTATION_H

#include "OriginalMatch.h"

class Team;
class Ball;

namespace original {
void presentMatch(const State &state, Team &left, Team &right, Ball &ball);

inline int themePlayerY(const PlayerState &player) {
  // DOS shifts the descending sprite down four rows and compensates in its
  // physics coordinates. GAV's theme frames have no such shift. Undo that
  // compensation only for display, including the last frame before landing.
  return player.y + (player.animation == 3 ? 4 : 0);
}
} // namespace original
#endif
