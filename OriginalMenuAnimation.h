#ifndef GAV_ORIGINAL_MENU_ANIMATION_H
#define GAV_ORIGINAL_MENU_ANIMATION_H
namespace original {
struct MenuPlayerState {
  int x, y, phase, animation;
};
struct MenuState {
  MenuPlayerState player[2];
  unsigned random;
};
class MenuAnimation {
  MenuState motion;
  int active;

public:
  MenuAnimation() { reset(); }
  void reset() {
    motion = MenuState();
    active = 1;
    for (int i = 0; i < 2; ++i) {
      motion.player[i].x = i ? 226 : 64;
      motion.player[i].y = 173;
      motion.player[i].phase = i - 1;
    }
  }
  void step() {
    static const int jump[38] = {-4, -4, -3, -3, -3, -3, -2, -2, -2, -2, -2, -1, -1,
                                 -1, -1, -1, -1, 0,  0,  0,  0,  1,  1,  1,  1,  1,
                                 1,  2,  2,  2,  2,  2,  3,  3,  3,  3,  4,  4};
    motion.random = (motion.random + 1u) & 65535u;
    if (motion.player[active].phase == -1)
      active = 1 - active;
    for (int i = 0; i < 2; ++i) {
      MenuPlayerState &p = motion.player[i];
      if (i == active && p.phase == -1)
        p.phase = 0;
      if (p.phase == -2) {
        p.y = 173;
        p.phase = -1;
        p.animation = 0;
      }
      if (p.phase != -1) {
        p.animation = (p.phase > 18) + 2;
        // DOS compensates for a four-row shift in its descending sprite.
        // GAV's menu sprites do not need that coordinate adjustment.
        // if (p.phase==19) p.y-=4;
        p.y += jump[p.phase++];
        if (p.phase > 37)
          p.phase = -2;
      } else
        p.animation = 0;
    }
  }
  const MenuState &state() const { return motion; }
  int activeSide() const { return active; }
};
} // namespace original
#endif
