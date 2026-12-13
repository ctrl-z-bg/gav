#ifndef GAV_ORIGINAL_MATCH_H
#define GAV_ORIGINAL_MATCH_H

// SDL-independent reconstruction of AV.EXE's discrete match simulation.
namespace original {
// Slots are interleaved left, right, second left, second right.
constexpr int MaxPlayers = 4;
constexpr int DefaultWinningScore = 15;

struct Inputs {
  bool left[MaxPlayers], right[MaxPlayers], jump[MaxPlayers];
  Inputs() {
    for (int i = 0; i < MaxPlayers; ++i)
      left[i] = right[i] = jump[i] = false;
  }
};
struct PlayerState {
  int x, y, phase, animation, lastAnimationX;
  bool contact;
};
struct State {
  PlayerState player[MaxPlayers];
  bool active[MaxPlayers];
  int winningScore;
  int ballSpeedPercent;
  int ballX, ballY, oldX, oldY, fixedX, fixedY, vx, vy;
  int scores[2], serving, lastContact, touches, boost;
  unsigned random;
  bool computer[MaxPlayers];
  int minBallY, servePlan, servePhase;
  int controlDirection[MaxPlayers];
  bool waitingServe, finished;
  int rallyTicks, winner, rallyMaxX, rallyMaxY;
  int ballFrame, ballFrameCountdown;
};
enum Event { PLAYER_HIT = 1, WALL_HIT = 2, NET_HIT = 4, POINT = 8, SIDE_OUT = 16, MATCH_WIN = 32 };
class Match {
public:
  State state;
  unsigned events;
  Match() { reset(); }
  void reset(int side = 0, int leftPlayers = 1, int rightPlayers = 1,
             int winningScore = DefaultWinningScore, int ballSpeedPercent = 100);
  void step(const Inputs &inputs);
  void computerInputs(int side, Inputs &inputs);
  void advanceAnimation();

public:
  // Phase entry points are exposed for differential testing against AV.EXE.
  void players(const Inputs &);
  void contacts(const Inputs &);
  bool moveBall();
  void resetBall(int side);
  void finishRally();
};
} // namespace original
#endif
