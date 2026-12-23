#include "RageSoundDriver_SDL.h"

#include <SDL.h>

#include <algorithm>

#include "RageLog.h"

REGISTER_SOUND_DRIVER_CLASS(SDL);

std::string RageSoundDriver_SDL::Init() {
  if (!SDL_WasInit(SDL_INIT_AUDIO) && SDL_InitSubSystem(SDL_INIT_AUDIO) != 0)
    return SDL_GetError();
  SDL_AudioSpec want, have;
  SDL_zero(want);
  want.freq = 44100;
  want.format = AUDIO_S16SYS;
  want.channels = 2;
  want.samples = 512;
  want.callback = Callback;
  want.userdata = this;
  m_iDevice = SDL_OpenAudioDevice(
      nullptr, 0, &want, &have,
      SDL_AUDIO_ALLOW_FREQUENCY_CHANGE | SDL_AUDIO_ALLOW_SAMPLES_CHANGE);
  if (m_iDevice == 0) return SDL_GetError();
  m_iSampleRate = have.freq;
  m_iBufferFrames = have.samples;
  SetDecodeBufferSize(std::max(2048, m_iBufferFrames * 4));
  LOG->Info("SDL audio: %s, %d Hz, %d frames", SDL_GetCurrentAudioDriver(),
            have.freq, have.samples);
  StartDecodeThread();
  SDL_PauseAudioDevice(m_iDevice, 0);
  return std::string();
}

RageSoundDriver_SDL::~RageSoundDriver_SDL() {
  if (m_iDevice) SDL_CloseAudioDevice(m_iDevice);
}

void RageSoundDriver_SDL::Callback(void* p, unsigned char* buf, int len) {
  auto* d = static_cast<RageSoundDriver_SDL*>(p);
  const int64_t iNow = SDL_GetPerformanceCounter();
  const int n = len / 4;
  const int64_t iStart = d->m_iFrames.load();
  d->Mix(reinterpret_cast<int16_t*>(buf), n, iStart, d->GetPosition());
  ++d->m_iSeq;
  d->m_iFrames = iStart + n;
  d->m_iTicks = iNow;
  ++d->m_iSeq;
}

float RageSoundDriver_SDL::GetPlayLatency() const {
  return static_cast<float>(m_iBufferFrames) / m_iSampleRate;
}

// The device asks for a buffer when it starts playing the one before it, so what
// is heard now is one buffer behind, plus the time since that request.
int64_t RageSoundDriver_SDL::GetPosition() const {
  int64_t iFrames, iTicks;
  uint32_t s;
  do {
    s = m_iSeq.load();
    iFrames = m_iFrames.load();
    iTicks = m_iTicks.load();
  } while ((s & 1) || s != m_iSeq.load());
  if (iTicks == 0) return 0;
  const double fSince =
      static_cast<double>(static_cast<int64_t>(SDL_GetPerformanceCounter()) - iTicks) /
      SDL_GetPerformanceFrequency();
  const int64_t iElapsed = std::min<int64_t>(
      static_cast<int64_t>(fSince * m_iSampleRate), m_iBufferFrames * 2);
  const int64_t iPos = std::max<int64_t>(0, iFrames - 2 * m_iBufferFrames + iElapsed);
  // Callbacks jitter: never let the song clock step back.
  int64_t iLast = m_iLast.load();
  while (iPos > iLast && !m_iLast.compare_exchange_weak(iLast, iPos)) {
  }
  return std::max(iPos, iLast);
}
