// CC fork: Android entry point. MainActivity sets CC_MOBILE_ZIP (the APK, which holds
// the game files) and CC_MOBILE_HOME (Android/data/<app>/files) before this runs.
#include <SDL.h>
#include <SDL_main.h>
#include <cstdlib>

extern int sm_main(int argc, char* argv[]);

extern "C" int SDL_main(int argc, char* argv[]) {
  if (const char* h = SDL_getenv("CC_MOBILE_HOME")) setenv("HOME", h, 1);
  const int r = sm_main(argc, argv);
  exit(r);  // the engine can't start twice in one process
}
