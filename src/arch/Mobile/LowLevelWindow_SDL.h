#ifndef LOW_LEVEL_WINDOW_SDL_H
#define LOW_LEVEL_WINDOW_SDL_H

#include <string>

#include "RageDisplay.h"
#include "arch/LowLevelWindow/LowLevelWindow.h"

struct SDL_Window;

// CC fork: one full-screen OpenGL ES 2 window, with desktop GL on top (gl4es).
class LowLevelWindow_SDL : public LowLevelWindow {
 public:
  LowLevelWindow_SDL();
  ~LowLevelWindow_SDL() override;

  void* GetProcAddress(std::string s) override;
  std::string TryVideoMode(const VideoModeParams& p, bool& bNewDeviceOut) override;
  void GetDisplaySpecs(DisplaySpecs& out) const override;
  void LogDebugInformation() const override;
  void SwapBuffers() override;
  const ActualVideoModeParams GetActualVideoModeParams() const override {
    return m_Params;
  }
  bool SupportsRenderToTexture() const override { return true; }
  RenderTarget* CreateRenderTarget() override { return nullptr; }

 private:
  SDL_Window* m_pWindow = nullptr;
  void* m_pContext = nullptr;
  ActualVideoModeParams m_Params;
};

#ifdef ARCH_LOW_LEVEL_WINDOW
#error "More than one LowLevelWindow selected!"
#endif
#define ARCH_LOW_LEVEL_WINDOW LowLevelWindow_SDL

#endif
