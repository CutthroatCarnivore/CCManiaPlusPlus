#include "LowLevelWindow_SDL.h"

#include <SDL.h>
#if defined(__APPLE__)
#include <SDL_syswm.h>
#endif

#include <algorithm>
#include <set>

#include "CCTouch.h"
#include "DisplaySpec.h"
#include "RageLog.h"

extern "C" {
void initialize_gl4es(void);
void set_getprocaddress(void* (*fn)(const char*));
void set_getmainfbsize(void (*fn)(int* w, int* h));
void* gl4es_GetProcAddress(const char* name);
void gl4es_pre_swap(void);
void gl4es_post_swap(void);
void cc_gl4es_set_default_fbo(unsigned int fbo);
}

static SDL_Window* g_pWindow = nullptr;

static void MainFBSize(int* w, int* h) {
  if (g_pWindow) SDL_GL_GetDrawableSize(g_pWindow, w, h);
}

LowLevelWindow_SDL::LowLevelWindow_SDL() {}

LowLevelWindow_SDL::~LowLevelWindow_SDL() {
  if (m_pContext) SDL_GL_DeleteContext(m_pContext);
  if (m_pWindow) SDL_DestroyWindow(m_pWindow);
  g_pWindow = nullptr;
}

void* LowLevelWindow_SDL::GetProcAddress(std::string s) {
  return gl4es_GetProcAddress(s.c_str());
}

std::string LowLevelWindow_SDL::TryVideoMode(
    const VideoModeParams& p, bool& bNewDeviceOut) {
  bNewDeviceOut = false;
  if (m_pWindow == nullptr) {
    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    Uint32 flags = SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN;
    int w = p.width, h = p.height;
#if defined(__ANDROID__) || defined(__APPLE__)
    SDL_DisplayMode m;
    if (SDL_GetCurrentDisplayMode(0, &m) == 0) {
      w = std::max(m.w, m.h);
      h = std::min(m.w, m.h);
    }
    flags |= SDL_WINDOW_FULLSCREEN | SDL_WINDOW_BORDERLESS |
             SDL_WINDOW_ALLOW_HIGHDPI | SDL_WINDOW_RESIZABLE;
#else
  // Touchscreen laptops: fill the screen (the Chromebook launcher asks for this).
  SDL_DisplayMode m;
  if (SDL_getenv("CC_MOBILE_FULLSCREEN") && SDL_GetCurrentDisplayMode(0, &m) == 0) {
    flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
    w = m.w;  // don't count on the window manager to grow it afterwards
    h = m.h;
  }
#endif
    m_pWindow = SDL_CreateWindow(
        "CCMania++", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, h, flags);
    if (m_pWindow == nullptr)
      return std::string("SDL_CreateWindow: ") + SDL_GetError();
    m_pContext = SDL_GL_CreateContext(m_pWindow);
    if (m_pContext == nullptr)
      return std::string("SDL_GL_CreateContext: ") + SDL_GetError();
    SDL_GL_MakeCurrent(m_pWindow, m_pContext);
    g_pWindow = m_pWindow;
    set_getprocaddress([](const char* n) { return SDL_GL_GetProcAddress(n); });
    set_getmainfbsize(MainFBSize);
    initialize_gl4es();
#if defined(__APPLE__)
    SDL_SysWMinfo info;
    SDL_VERSION(&info.version);
    if (SDL_GetWindowWMInfo(m_pWindow, &info))
      cc_gl4es_set_default_fbo(info.info.uikit.framebuffer);
#endif
    bNewDeviceOut = true;
  }
  SDL_GL_SetSwapInterval(p.vsync ? 1 : 0);

  int w = 0, h = 0, ww = 0, wh = 0;
  SDL_GL_GetDrawableSize(m_pWindow, &w, &h);
  SDL_GetWindowSize(m_pWindow, &ww, &wh);
  VideoModeParams q = p;
  q.width = w;
  q.height = h;
  q.windowed = false;
  q.fDisplayAspectRatio = static_cast<float>(w) / std::max(1, h);
  m_Params = ActualVideoModeParams(q, w, h, false);
  return std::string();
}

void LowLevelWindow_SDL::GetDisplaySpecs(DisplaySpecs& out) const {
  SDL_DisplayMode m;
  if (SDL_GetCurrentDisplayMode(0, &m) != 0) return;
  DisplayMode d = {
      static_cast<unsigned int>(std::max(m.w, m.h)),
      static_cast<unsigned int>(std::min(m.w, m.h)),
      static_cast<double>(m.refresh_rate > 0 ? m.refresh_rate : 60)};
  const RectI r(0, 0, d.width, d.height);
  out.insert(DisplaySpec("", "Screen", {d}, d, r));
}

void LowLevelWindow_SDL::LogDebugInformation() const {
  LOG->Info("SDL window %dx%d (%s)", m_Params.width, m_Params.height,
            SDL_GetCurrentVideoDriver());
}

void LowLevelWindow_SDL::SwapBuffers() {
  CCTouch::Draw(m_Params.width, m_Params.height);
  gl4es_pre_swap();
  SDL_GL_SwapWindow(m_pWindow);
  gl4es_post_swap();
}
