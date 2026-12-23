# CCMania++ mobile port (Android + iOS) — work in progress

Status as of 12/22/2026. Nothing here is playable on a phone yet.

## Plan
One shared mobile layer for both platforms:
- Graphics: keep the existing OpenGL renderer and run it on OpenGL ES 2 through
  gl4es (https://github.com/ptitSeb/gl4es, MIT), with the fixes in `gl4es-cc-fixes.patch`.
- Window, touch, controllers and sound: SDL2 (new LowLevelWindow, InputHandler and
  RageSoundDriver backends).
- Touch: on-screen arrow pads during gameplay, tap and swipe navigation in menus.
- Android: NDK build + APK. iOS: Xcode build + IPA for sideloading.

## Proven so far (Linux, Mesa llvmpipe, OpenGL ES 2 through gl4es)
- The engine starts, loads the theme and renders the title screen and menus correctly.
  Run the Linux build with gl4es's libGL in front of libOpenGL.so.0 / libGLX.so.0:
  `LIBGL_ES=2 LIBGL_GL=21 LD_LIBRARY_PATH=<dir with the gl4es symlinks> ./itgmania`
- Two gl4es bugs fixed: its alpha-test wrapper declared `_gl4es_FragColor` and
  `_gl4es_AlphaRef` on "the line before main", which lands inside a function when the
  word "main" appears earlier in the shader.

## Open problems
- Gameplay draws a white full-screen layer on ES 2 (HUD text still shows on top). Suspects:
  the default starfield background shader (Kirby/starfield.frag) and the AFT screen capture
  (CCCaptureScreen -> glCopyTexSubImage2D). `LIBGL_COPY=1` did not change it.
- Shaders that rely on desktop GLSL 1.20 features fail to compile on ES and are skipped:
  uniform initializers and implicit int-to-float conversion (tillvit/bloom.frag,
  Lego/vignette.frag), and `Data/Shaders/GLSL/Texture matrix scaling.vert` fails to link.
- Not started: SDL2 backends, touch controls, file layout on the device, Android and iOS
  build projects, packaging.
