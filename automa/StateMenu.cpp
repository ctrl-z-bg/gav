#include "StateMenu.h"
#include "Theme.h"

StateMenu::StateMenu()
    : _mr(mroot), displayWidth(0), displayHeight(0), displayEnvWidth(0), displayEnvHeight(0),
      animationClock(0), lastDraw(0) {
  displayPlayers[0] = displayPlayers[1] = NULL;
}
StateMenu::~StateMenu() {
  delete displayPlayers[0];
  delete displayPlayers[1];
}
void StateMenu::syncPlayers() {
  // Theme/resolution changes rebuild only presentation objects, not jump state.
  if (displayPlayers[0] && displayTheme == CurrentTheme->name() &&
      displayWidth == configuration.resolution.x && displayHeight == configuration.resolution.y &&
      displayEnvWidth == configuration.SCREEN_WIDTH &&
      displayEnvHeight == configuration.SCREEN_HEIGHT)
    return;
  delete displayPlayers[0];
  delete displayPlayers[1];
  displayPlayers[0] =
    new LogicalFrameSeq(CurrentTheme->leftmale(), configuration.playerFrameConf.nPlayerFrames);
  displayPlayers[1] =
    new LogicalFrameSeq(CurrentTheme->rightmale(), configuration.playerFrameConf.nPlayerFrames);
  displayTheme = CurrentTheme->name();
  displayWidth = configuration.resolution.x;
  displayHeight = configuration.resolution.y;
  displayEnvWidth = configuration.SCREEN_WIDTH;
  displayEnvHeight = configuration.SCREEN_HEIGHT;
}
void StateMenu::drawPlayers() {
  syncPlayers();
  const float sx = configuration.SCREEN_WIDTH / 320.0f, sy = configuration.SCREEN_HEIGHT / 200.0f;
  for (int side = 0; side < 2; ++side) {
    FrameSeq *frames = displayPlayers[side];
    const original::MenuPlayerState &source = animation.state().player[side];
    const PlayerFrameConf_t &conf = configuration.playerFrameConf;
    const int mapping[4] = {conf.playerStillB - 1, conf.playerRunE - 1, conf.playerJmpB - 1,
                            conf.playerJmpE - 1};
    SDL_Rect position = {int((source.x + 18.5f) * sx - frames->width() / 2.0f),
                         configuration.FLOOR_ORD - frames->height() + int((source.y - 173) * sy), 0,
                         0};
    frames->blit(mapping[source.animation & 3] % conf.nPlayerFrames, screen, &position);
  }
}
int StateMenu::execute(InputState *is, unsigned int ticks, unsigned int prevTicks, int firstTime) {
  if (firstTime) {
    animation.reset();
    animationClock = 0;
    lastDraw = ticks;
  }
  unsigned elapsed = firstTime ? 0 : ticks - prevTicks;
  if (elapsed > 250)
    elapsed = 0;
  animationClock += static_cast<unsigned long long>(elapsed) * 60u;
  bool moved = false;
  while (animationClock >= 1000) {
    animationClock -= 1000;
    animation.step();
    moved = true;
  }
  if (firstTime || moved || ticks - lastDraw > 50) {
    SDL_Rect rect = {0, 0, background->width(), background->height()};
    background->blit(0, screen, &rect);
    drawPlayers();
    int result = _mr->execute(is);
    presentScreen();
    lastDraw = ticks;
    return result;
  }
  if (is->getF()[0])
    return NO_TRANSITION + 1;
  return NO_TRANSITION;
}
