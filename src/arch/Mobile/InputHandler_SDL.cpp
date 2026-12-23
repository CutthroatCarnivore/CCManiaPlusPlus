#include "InputHandler_SDL.h"

#include <SDL.h>
#include <unistd.h>

#include <cmath>
#include <cstdlib>
#include <string>

#include "RageInputDevice.h"
#include "RageLog.h"
#include "Screen.h"
#include "ScreenManager.h"
#include "arch/ArchHooks/ArchHooks.h"

REGISTER_INPUT_HANDLER_CLASS(SDL);

struct InputHandler_SDL::Queued {
  SDL_Event e;
  RageTimer ts;
};

// Runs the moment the system reports the event, so timing doesn't depend on when
// the next frame is drawn.
int InputHandler_SDL::Watch(void* p, void* pe) {
  const SDL_Event& e = *static_cast<SDL_Event*>(pe);
  switch (e.type) {
    case SDL_FINGERDOWN: case SDL_FINGERUP: case SDL_FINGERMOTION:
    case SDL_KEYDOWN: case SDL_KEYUP:
    case SDL_JOYBUTTONDOWN: case SDL_JOYBUTTONUP:
    case SDL_JOYHATMOTION: case SDL_JOYAXISMOTION:
    case SDL_JOYDEVICEADDED: case SDL_JOYDEVICEREMOVED: {
      auto* h = static_cast<InputHandler_SDL*>(p);
      std::lock_guard<std::mutex> l(h->m_Lock);
      Queued q;
      q.e = e;
      q.ts.Touch();
      h->m_Queue.push_back(q);
      break;
    }
    default:
      break;
  }
  return 1;
}

InputHandler_SDL::InputHandler_SDL() {
  SDL_InitSubSystem(SDL_INIT_JOYSTICK);
  SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
  OpenJoysticks();
  SDL_AddEventWatch(reinterpret_cast<SDL_EventFilter>(Watch), this);
}

InputHandler_SDL::~InputHandler_SDL() {
  SDL_DelEventWatch(reinterpret_cast<SDL_EventFilter>(Watch), this);
  for (void* s : m_Sticks) SDL_JoystickClose(static_cast<SDL_Joystick*>(s));
}

void InputHandler_SDL::OpenJoysticks() {
  for (void* s : m_Sticks) SDL_JoystickClose(static_cast<SDL_Joystick*>(s));
  m_Sticks.clear();
  for (int i = 0; i < SDL_NumJoysticks() && i < NUM_JOYSTICKS; ++i) {
    SDL_Joystick* s = SDL_JoystickOpen(i);
    if (s == nullptr) continue;
    // Phones report motion sensors as a joystick with no buttons.
    if (SDL_JoystickNumButtons(s) == 0) {
      SDL_JoystickClose(s);
      continue;
    }
    m_Sticks.push_back(s);
  }
}

void InputHandler_SDL::GetDevicesAndDescriptions(std::vector<InputDeviceInfo>& v) {
  v.push_back(InputDeviceInfo(DEVICE_KEYBOARD, "Touch screen"));
  for (size_t i = 0; i < m_Sticks.size(); ++i) {
    const char* n = SDL_JoystickName(static_cast<SDL_Joystick*>(m_Sticks[i]));
    v.push_back(InputDeviceInfo(enum_add2(DEVICE_JOY1, i), n ? n : "Controller"));
  }
  m_bDevicesChanged = false;
}

void InputHandler_SDL::SetTouch(CCTouch::Button b, bool bDown, const RageTimer& ts) {
  if (b == CCTouch::NONE) return;
  static const DeviceButton k[] = {KEY_LEFT, KEY_DOWN, KEY_UP, KEY_RIGHT, KEY_ENTER, KEY_ESC};
  // Two fingers may share a button: it's released with the last one.
  if (bDown ? m_iHeld[b]++ != 0 : (m_iHeld[b] == 0 || --m_iHeld[b] != 0)) return;
  CCTouch::SetHeld(b, bDown);
  ButtonPressed(DeviceInput(DEVICE_KEYBOARD, k[b], bDown ? 1.0f : 0.0f, ts));
}

void InputHandler_SDL::Pulse(CCTouch::Button b, const RageTimer& ts) {
  SetTouch(b, true, ts);
  m_Release.push_back(b);
}

static DeviceButton KeyFromSDL(const SDL_Keysym& k) {
  if (k.sym >= 32 && k.sym < 127) return static_cast<DeviceButton>(k.sym);
  if (k.sym >= SDLK_F1 && k.sym <= SDLK_F12) return enum_add2(KEY_F1, k.sym - SDLK_F1);
  switch (k.sym) {
    case SDLK_LEFT: return KEY_LEFT;
    case SDLK_RIGHT: return KEY_RIGHT;
    case SDLK_UP: return KEY_UP;
    case SDLK_DOWN: return KEY_DOWN;
    case SDLK_RETURN: case SDLK_KP_ENTER: return KEY_ENTER;
    case SDLK_ESCAPE: case SDLK_AC_BACK: return KEY_ESC;
    case SDLK_BACKSPACE: return KEY_BACK;
    case SDLK_TAB: return KEY_TAB;
    case SDLK_DELETE: return KEY_DEL;
    case SDLK_HOME: return KEY_HOME;
    case SDLK_END: return KEY_END;
    case SDLK_PAGEUP: return KEY_PGUP;
    case SDLK_PAGEDOWN: return KEY_PGDN;
    case SDLK_LSHIFT: return KEY_LSHIFT;
    case SDLK_RSHIFT: return KEY_RSHIFT;
    case SDLK_LCTRL: return KEY_LCTRL;
    case SDLK_RCTRL: return KEY_RCTRL;
    default: return DeviceButton_Invalid;
  }
}

void InputHandler_SDL::Handle(const Queued& q) {
  const SDL_Event& e = q.e;
  auto Stick = [&](SDL_JoystickID id) {
    for (size_t i = 0; i < m_Sticks.size(); ++i)
      if (SDL_JoystickInstanceID(static_cast<SDL_Joystick*>(m_Sticks[i])) == id)
        return static_cast<int>(i);
    return -1;
  };
  switch (e.type) {
    case SDL_FINGERDOWN: {
      CCTouch::SetTouchSeen();
      Finger& f = m_Fingers[e.tfinger.fingerId];
      f = Finger();
      f.x0 = f.x = e.tfinger.x;
      f.y0 = f.y = e.tfinger.y;
      f.bGameplay = m_bGameplay;
      const CCTouch::Button b = CCTouch::HitTest(f.x, f.y);
      // In menus the middle waits: a tap is Start, a drag is an arrow.
      if (m_bGameplay || b != CCTouch::START) {
        f.btn = b;
        SetTouch(b, true, q.ts);
      }
      break;
    }
    case SDL_FINGERMOTION: {
      auto it = m_Fingers.find(e.tfinger.fingerId);
      if (it == m_Fingers.end()) break;
      Finger& f = it->second;
      f.x = e.tfinger.x;
      f.y = e.tfinger.y;
      if (f.bGameplay) {  // slide from one arrow to the next
        const CCTouch::Button b = CCTouch::HitTest(f.x, f.y);
        if (b != f.btn && f.btn != CCTouch::BACK && b != CCTouch::BACK) {
          SetTouch(f.btn, false, q.ts);
          f.btn = b;
          SetTouch(b, true, q.ts);
        }
      } else if (f.btn == CCTouch::NONE) {
        const float dx = (f.x - f.x0) * 1.8f, dy = f.y - f.y0;
        if (std::fabs(dx) > .13f || std::fabs(dy) > .13f) {
          if (std::fabs(dx) > std::fabs(dy)) {
            Pulse(dx < 0 ? CCTouch::LEFT : CCTouch::RIGHT, q.ts);
          } else {
            Pulse(dy < 0 ? CCTouch::UP : CCTouch::DOWN, q.ts);
          }
          f.bMoved = true;
          f.x0 = f.x;  // keep dragging to keep scrolling
          f.y0 = f.y;
        }
      }
      break;
    }
    case SDL_FINGERUP: {
      auto it = m_Fingers.find(e.tfinger.fingerId);
      if (it == m_Fingers.end()) break;
      const Finger f = it->second;
      m_Fingers.erase(it);
      if (f.btn != CCTouch::NONE) {
        SetTouch(f.btn, false, q.ts);
      } else if (!f.bGameplay && !f.bMoved) {
        Pulse(CCTouch::START, q.ts);
      }
      break;
    }
    case SDL_KEYDOWN:
    case SDL_KEYUP: {
      if (e.key.repeat) break;
      const DeviceButton b = KeyFromSDL(e.key.keysym);
      if (b != DeviceButton_Invalid)
        ButtonPressed(DeviceInput(
            DEVICE_KEYBOARD, b, e.type == SDL_KEYDOWN ? 1.0f : 0.0f, q.ts));
      break;
    }
    case SDL_JOYBUTTONDOWN:
    case SDL_JOYBUTTONUP: {
      const int i = Stick(e.jbutton.which);
      if (i >= 0 && e.jbutton.button < 32)
        ButtonPressed(DeviceInput(
            enum_add2(DEVICE_JOY1, i), enum_add2(JOY_BUTTON_1, e.jbutton.button),
            e.type == SDL_JOYBUTTONDOWN ? 1.0f : 0.0f, q.ts));
      break;
    }
    case SDL_JOYHATMOTION: {
      const int i = Stick(e.jhat.which);
      if (i < 0 || e.jhat.hat != 0) break;
      const InputDevice d = enum_add2(DEVICE_JOY1, i);
      const Uint8 v = e.jhat.value;
      ButtonPressed(DeviceInput(d, JOY_HAT_LEFT, (v & SDL_HAT_LEFT) ? 1.f : 0.f, q.ts));
      ButtonPressed(DeviceInput(d, JOY_HAT_RIGHT, (v & SDL_HAT_RIGHT) ? 1.f : 0.f, q.ts));
      ButtonPressed(DeviceInput(d, JOY_HAT_UP, (v & SDL_HAT_UP) ? 1.f : 0.f, q.ts));
      ButtonPressed(DeviceInput(d, JOY_HAT_DOWN, (v & SDL_HAT_DOWN) ? 1.f : 0.f, q.ts));
      break;
    }
    case SDL_JOYAXISMOTION: {
      const int i = Stick(e.jaxis.which);
      if (i < 0 || e.jaxis.axis > 1) break;
      const InputDevice d = enum_add2(DEVICE_JOY1, i);
      const float v = e.jaxis.value / 32767.0f;
      const bool x = e.jaxis.axis == 0;
      ButtonPressed(DeviceInput(d, x ? JOY_LEFT : JOY_UP, v < 0 ? -v : 0.f, q.ts));
      ButtonPressed(DeviceInput(d, x ? JOY_RIGHT : JOY_DOWN, v > 0 ? v : 0.f, q.ts));
      break;
    }
    case SDL_JOYDEVICEADDED:
    case SDL_JOYDEVICEREMOVED:
      OpenJoysticks();
      m_bDevicesChanged = true;
      break;
    default:
      break;
  }
}

// Hands-free check for machines that can't touch the glass: with a file
// named cc_test_taps in the game folder, fingers tap the middle of every menu and roll over the four columns in a song.
static void TestTaps(bool bGameplay) {
  static const bool bOn = [] {
    const char* h = std::getenv("CC_MOBILE_HOME");
    return h && access((std::string(h) + "/cc_test_taps").c_str(), F_OK) == 0;
  }();
  static Uint32 next = 9000;
  static bool bDown = false;
  static int n = 0;
  if (!bOn || SDL_GetTicks() < next) return;
  SDL_Event e = {};
  e.type = bDown ? SDL_FINGERUP : SDL_FINGERDOWN;
  e.tfinger.touchId = 77;
  e.tfinger.fingerId = 77;
  e.tfinger.x = bGameplay ? .125f + .25f * (n % 4) : .5f;
  e.tfinger.y = bGameplay ? .8f : .5f;
  SDL_PushEvent(&e);
  if (bDown) ++n;
  bDown = !bDown;
  next = SDL_GetTicks() + (bDown || bGameplay ? 60 : 4000);
}

void InputHandler_SDL::Update() {
  SDL_Event e;
  while (SDL_PollEvent(&e)) {
    if (e.type == SDL_QUIT || e.type == SDL_APP_TERMINATING) ArchHooks::SetUserQuit();
    if (e.type == SDL_APP_DIDENTERFOREGROUND) HOOKS->SetHasFocus(true);
    if (e.type == SDL_APP_WILLENTERBACKGROUND) HOOKS->SetHasFocus(false);
  }

  Screen* pScreen = SCREENMAN ? SCREENMAN->GetTopScreen() : nullptr;
  const bool bGameplay = pScreen && pScreen->GetScreenType() == gameplay;
  TestTaps(bGameplay);
  RageTimer now;
  now.Touch();
  if (bGameplay != m_bGameplay) {
    // The layout changed under the player's fingers: let everything go.
    for (auto& f : m_Fingers) {
      SetTouch(f.second.btn, false, now);
      f.second.btn = CCTouch::NONE;
      f.second.bMoved = true;
      f.second.bGameplay = bGameplay;
    }
    m_bGameplay = bGameplay;
    CCTouch::SetGameplay(bGameplay);
  }
  std::vector<CCTouch::Button> release;
  release.swap(m_Release);
  for (CCTouch::Button b : release) SetTouch(b, false, now);

  std::vector<Queued> v;
  {
    std::lock_guard<std::mutex> l(m_Lock);
    v.swap(m_Queue);
  }
  for (const Queued& q : v) Handle(q);
  UpdateTimer();
}
