#ifndef RAGE_SOUND_DRIVER_SDL_H
#define RAGE_SOUND_DRIVER_SDL_H

#include <atomic>
#include <cstdint>
#include <string>

#include "arch/Sound/RageSoundDriver.h"

class RageSoundDriver_SDL : public RageSoundDriver {
 public:
  RageSoundDriver_SDL() {}
  ~RageSoundDriver_SDL() override;
  std::string Init() override;
  int64_t GetPosition() const override;
  float GetPlayLatency() const override;
  int GetSampleRate() const override { return m_iSampleRate; }

 private:
  static void Callback(void* p, unsigned char* buf, int len);
  unsigned int m_iDevice = 0;
  int m_iSampleRate = 44100;
  int m_iBufferFrames = 512;
  // Written by the audio callback; m_iSeq is odd while it's writing.
  std::atomic<uint32_t> m_iSeq{0};
  std::atomic<int64_t> m_iFrames{0};  // handed to the device so far
  std::atomic<int64_t> m_iTicks{0};   // when that happened
  mutable std::atomic<int64_t> m_iLast{0};
};

#endif
