# CCMania++ on phones

The phone version is the normal engine and theme with a small set of phone drivers in
`src/arch/Mobile/` (SDL2 for the window, sound, touch and controllers) and
[gl4es](https://github.com/ptitSeb/gl4es) under the renderer. `src/CCShaderES.cpp` rewrites the
theme's desktop shaders for OpenGL ES as they load.

| | |
|---|---|
| Android | `Mobile/android/` (Gradle). `.github/workflows/android.yml` builds the APK and plays a song on an emulator by touch. |
| iPhone and iPad | `cmake -S Mobile -B build-ios -G "Unix Makefiles" -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=14.0 -DCC_SDL_DIR=... -DCC_GL4ES_DIR=...`, then `Mobile/ios-package.sh` makes the unsigned IPA. |
| PC | The same CMake project builds a Linux program that runs the phone code, for testing (a mouse is a finger). |

Sources: SDL 2.32.10, and gl4es `afa2a3466a91b6e84c284e95e7586107c4cbd869` with `gl4es-cc-fixes.patch` applied.

## Touch controls

- In a song: four columns across the bottom half, Left Down Up Right. Any number of fingers, sliding allowed.
- In menus: tap the middle for Start, tap a screen edge for that arrow, or swipe in the middle.
- Top-left corner: Back (hold it in a song).

## Testing without touching the glass

Put an empty file named `cc_test_taps` in the game folder and the app taps through the menus and
rolls over the four columns by itself. Put `off` in `Save/CC_Autoplay.txt` to have those taps judged.

## Not done

Background videos, USB lights, and pads that need a raw USB driver.
