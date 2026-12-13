#ifndef GAV_ORIGINAL_SOUND_H
#define GAV_ORIGINAL_SOUND_H

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace original {

class Sound {
public:
  void configure(unsigned sampleRate, unsigned prerollFrames = 0);
  void enqueueRallyTick(bool point, unsigned tickHz);
  void enqueueMenuPulse();
  void clear();
  void mix(std::int16_t *pcm, std::size_t frames);

private:
  struct Segment {
    std::size_t wave;
    unsigned frames;
    unsigned gap;
    unsigned ramp;
    double scale;
  };

  void enqueue(const Segment &segment);
  Segment rallySegment(bool point, unsigned frames) const;

  unsigned rate = 0;
  unsigned preroll = 0;
  unsigned delay = 0;
  unsigned position = 0;
  unsigned tickRemainder = 0;
  unsigned tickRate = 0;
  std::size_t head = 0;
  std::size_t queued = 0;
  std::array<Segment, 64> queue;
  std::array<std::vector<double>, 3> waves;
  std::vector<double> rallyRamp;
};

} // namespace original

#ifdef AUDIO
void playOriginalRallyTick(bool point, unsigned tickHz);
void playOriginalMenuPulse();
void clearOriginalAudio();
#endif

#endif
