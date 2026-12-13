#include "OriginalSound.h"
#include <algorithm>
#include <cmath>

namespace original {
namespace {
constexpr double pitClock = 1193181.0;
constexpr double pi = 3.14159265358979323846;
constexpr unsigned maxRallyHz = 240;
constexpr unsigned minRallyHz = 20;
constexpr int divisors[] = {238, 11931, 298};
constexpr std::size_t menuWave = 2;

double rampGain(unsigned frame, unsigned ramp) {
  return (1 - std::cos(pi * frame / ramp)) / 2;
}

void makeWave(std::vector<double> &wave, unsigned rate, int divisor, unsigned frames) {
  const double frequency = pitClock / divisor;
  const unsigned harmonics = static_cast<unsigned>(rate / (2 * frequency));
  wave.assign(frames, 0);
  for (unsigned frame = 0; frame < frames; ++frame) {
    for (unsigned harmonic = 1; harmonic <= harmonics; harmonic += 2)
      wave[frame] += std::sin(2 * pi * frequency * harmonic * frame / rate) / harmonic;
  }
}
} // namespace

void Sound::configure(unsigned sampleRate, unsigned prerollFrames) {
  clear();
  rate = sampleRate;
  preroll = prerollFrames;
  if (!rate)
    return;

  for (std::size_t wave = 0; wave < menuWave; ++wave)
    makeWave(waves[wave], rate, divisors[wave], (rate + minRallyHz - 1) / minRallyHz);

  const unsigned menuFrames = std::lround(2 * rate * divisors[menuWave] / pitClock);
  auto &menu = waves[menuWave];
  makeWave(menu, rate, divisors[menuWave], menuFrames);
  double peak = 0;
  for (unsigned frame = 0; frame < menuFrames; ++frame) {
    menu[frame] *= rampGain(std::min(frame, menuFrames - 1 - frame), (menuFrames + 1) / 2);
    peak = std::max(peak, std::abs(menu[frame]));
  }
  if (peak > 0)
    for (double &sample : menu)
      sample *= 0.018 * 32767 / peak;

  const unsigned ramp = std::max(1L, std::lround(rate * 0.00025));
  rallyRamp.resize(ramp + 1);
  for (unsigned frame = 0; frame <= ramp; ++frame)
    rallyRamp[frame] = rampGain(frame, ramp);
}

void Sound::enqueue(const Segment &segment) {
  if (queued == queue.size())
    return;
  queue[(head + queued) % queue.size()] = segment;
  ++queued;
}

Sound::Segment Sound::rallySegment(bool point, unsigned frames) const {
  const unsigned gap = std::min(frames, static_cast<unsigned>(std::lround(rate * 0.003)));
  const unsigned ramp = rallyRamp.size() - 1;
  const std::size_t wave = point ? 0 : 1;
  double peak = 0;
  for (unsigned frame = 0; frame < frames - gap; ++frame)
    peak = std::max(peak, std::abs(waves[wave][frame]));
  return {wave, frames, gap, ramp, peak > 0 ? 0.18 * 32767 / peak : 0};
}

void Sound::enqueueRallyTick(bool point, unsigned tickHz) {
  if (!rate || tickHz < minRallyHz || tickHz > maxRallyHz)
    return;

  if (tickHz != tickRate) {
    tickRate = tickHz;
    tickRemainder = 0;
  }
  const unsigned budget = rate + tickRemainder;
  tickRemainder = budget % tickHz;
  if (budget < tickHz)
    return;
  if (!queued)
    delay = preroll;
  enqueue(rallySegment(point, budget / tickHz));
}

void Sound::enqueueMenuPulse() {
  if (rate && !waves[menuWave].empty())
    enqueue({menuWave, static_cast<unsigned>(waves[menuWave].size()), 0, 0, 1});
}

void Sound::clear() {
  delay = position = tickRemainder = tickRate = 0;
  head = queued = 0;
}

void Sound::mix(std::int16_t *pcm, std::size_t frames) {
  const auto skipped = std::min<std::size_t>(frames, delay);
  delay -= skipped;
  for (std::size_t frame = skipped; frame < frames && queued; ++frame) {
    const Segment &segment = queue[head];
    if (position >= segment.gap) {
      const unsigned waveFrame = position - segment.gap;
      double gain = segment.scale;
      if (segment.ramp) {
        const unsigned edge = std::min({waveFrame, segment.frames - 1 - position, segment.ramp});
        gain *= rallyRamp[edge];
      }
      const long sample = pcm[frame] + std::lround(waves[segment.wave][waveFrame] * gain);
      pcm[frame] = std::max(-32768L, std::min(32767L, sample));
    }
    if (++position == segment.frames) {
      position = 0;
      head = (head + 1) % queue.size();
      --queued;
    }
  }
}
} // namespace original
