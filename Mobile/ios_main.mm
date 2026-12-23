// CC fork: iPhone and iPad entry point.
#import <UIKit/UIKit.h>
#include <SDL.h>
#include <SDL_main.h>
#include <cstdlib>

extern int sm_main(int argc, char* argv[]);

int main(int argc, char* argv[]) {
  @autoreleasepool {
    // The game files are one stored zip: a sideloading app signs one file, not thousands.
    NSString* data = [[[NSBundle mainBundle] bundlePath] stringByAppendingPathComponent:@"Game.zip"];
    // Shows up in the Files app as "CCMania++": drop song packs into Songs.
    NSString* docs = [NSSearchPathForDirectoriesInDomains(NSDocumentDirectory, NSUserDomainMask, YES) firstObject];
    setenv("CC_MOBILE_ZIP", data.fileSystemRepresentation, 1);
    setenv("CC_MOBILE_HOME", docs.fileSystemRepresentation, 1);
    setenv("HOME", docs.fileSystemRepresentation, 1);
    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
    SDL_SetHint(SDL_HINT_IOS_HIDE_HOME_INDICATOR, "2");
    SDL_SetHint(SDL_HINT_AUDIO_CATEGORY, "playback");
  }
  return sm_main(argc, argv);
}
