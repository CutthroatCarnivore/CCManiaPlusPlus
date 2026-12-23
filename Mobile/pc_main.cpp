// Runs the phone version on a Linux PC: CC_MOBILE_DATA and CC_MOBILE_HOME say where
// the game files and the writable folder are. The mouse acts as a finger.
#include <SDL.h>
extern int sm_main(int argc, char* argv[]);
int main(int argc, char* argv[]) {
  SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "1");
  return sm_main(argc, argv);
}
