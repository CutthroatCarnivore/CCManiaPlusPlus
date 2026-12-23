#ifndef INPUT_HANDLER_SDL_H
#define INPUT_HANDLER_SDL_H

#include <map>
#include <mutex>
#include <vector>

#include "CCTouch.h"
#include "RageTimer.h"
#include "arch/InputHandler/InputHandler.h"

// CC fork: touch, dance pads / controllers and keyboards on phones.
class InputHandler_SDL : public InputHandler {
 public:
  InputHandler_SDL();
  ~InputHandler_SDL() override;
  void Update() override;
  bool DevicesChanged() override { return m_bDevicesChanged; }
  void GetDevicesAndDescriptions(std::vector<InputDeviceInfo>& v) override;

 private:
  struct Finger {
    CCTouch::Button btn = CCTouch::NONE;
    float x0 = 0, y0 = 0, x = 0, y = 0;
    bool bGameplay = false, bMoved = false;
  };
  struct Queued;
  static int Watch(void* p, void* e);
  void Handle(const Queued& q);
  void SetTouch(CCTouch::Button b, bool bDown, const RageTimer& ts);
  void Pulse(CCTouch::Button b, const RageTimer& ts);
  void OpenJoysticks();

  std::mutex m_Lock;
  std::vector<Queued> m_Queue;
  std::map<long long, Finger> m_Fingers;
  int m_iHeld[CCTouch::NUM_BUTTONS] = {};
  std::vector<CCTouch::Button> m_Release;  // taps, let go on the next update
  std::vector<void*> m_Sticks;
  bool m_bDevicesChanged = false;
  bool m_bGameplay = false;
};

#endif
