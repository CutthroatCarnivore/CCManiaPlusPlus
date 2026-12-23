# CC fork: the phone version of CCMania++ (Android and iOS), as one library/app
# around the normal engine sources. Also builds on Linux to test the phone code on a PC.
#   cmake -G Ninja -S Mobile -B build-mobile -DCC_SDL_DIR=<SDL2 source> -DCC_GL4ES_DIR=<gl4es source>
cmake_minimum_required(VERSION 3.20)
project(CCManiaMobile C CXX)

set(CC_SDL_DIR "" CACHE PATH "SDL2 source folder")
set(CC_GL4ES_DIR "" CACHE PATH "gl4es source folder, with gl4es-cc-fixes.patch applied")
get_filename_component(ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

set(CC_IOS FALSE)
if(CMAKE_SYSTEM_NAME STREQUAL "iOS")
  set(CC_IOS TRUE)
endif()

# --- SDL2 -----------------------------------------------------------------
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST OFF CACHE BOOL "" FORCE)
if(ANDROID)
  set(SDL_SHARED ON CACHE BOOL "" FORCE)
  set(SDL_STATIC OFF CACHE BOOL "" FORCE)
endif()
add_subdirectory("${CC_SDL_DIR}" sdl EXCLUDE_FROM_ALL)

# --- gl4es ----------------------------------------------------------------
file(GLOB GL4ES_SRC "${CC_GL4ES_DIR}/src/gl/*.c" "${CC_GL4ES_DIR}/src/gl/*/*.c" "${CC_GL4ES_DIR}/src/glx/hardext.c")
add_library(gl4es STATIC ${GL4ES_SRC})
target_include_directories(gl4es PRIVATE "${CC_GL4ES_DIR}/include" "${CC_GL4ES_DIR}/src")
target_compile_definitions(gl4es PRIVATE NOX11 NOEGL STATICLIB DEFAULT_ES=2 NO_INIT_CONSTRUCTOR NO_LOADER)
target_compile_options(gl4es PRIVATE -w -funwind-tables -fvisibility=hidden -std=gnu11)
if(ANDROID)
  target_compile_definitions(gl4es PRIVATE ANDROID)
  target_link_libraries(gl4es PUBLIC log)
endif()

# --- the engine's own libraries --------------------------------------------
set(SM_EXTERN_DIR "${ROOT}/extern")
set(SM_CMAKE_DIR "${ROOT}/CMake")
set(SM_SRC_DIR "${ROOT}/src")
set(SM_ROOT_DIR "${ROOT}")
set(SM_GENERATED_SRC_DIR "${PROJECT_BINARY_DIR}/generated")
include("${ROOT}/CMake/CMakeMacros.cmake")
include("${ROOT}/CMake/SMDefs.cmake" OPTIONAL)
set(WITH_PORTABLE_TOMCRYPT ON)
set(HAS_PTHREAD TRUE)
set(CC_MOBILE TRUE)
add_subdirectory("${ROOT}/extern" extern)
target_compile_definitions(glew PRIVATE CC_MOBILE GLEW_NO_GLU)
target_compile_definitions(lua-5.1 PRIVATE CC_MOBILE)
if(ANDROID)
  # Lua keeps a string's text right after its header, which Android's strchr check
  # mistakes for reading past the end and aborts.
  target_compile_options(lua-5.1 PRIVATE -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=0)
endif()

set(SM_VERSION_GIT "${SM_VERSION_TRADITIONAL}")
string(TIMESTAMP SM_TIMESTAMP_DATE "%Y%m%d")
string(TIMESTAMP SM_TIMESTAMP_TIME "%H:%M:%S")
configure_file("${SM_SRC_DIR}/verstub.cpp.in" "${SM_GENERATED_SRC_DIR}/verstub.cpp")

# --- engine sources: the shared lists, minus every desktop driver -----------
set(_APPLE "${APPLE}")
set(APPLE FALSE)
set(LINUX FALSE)
set(MACOSX FALSE)
set(X11_FOUND FALSE)
foreach(f arch rage os actor screen data file-types globals singletons)
  include("${SM_SRC_DIR}/CMakeData-${f}.cmake")
endforeach()
set(APPLE "${_APPLE}")
set(SRC ${SMDATA_GLOBAL_FILES_SRC} ${SMDATA_GLOBAL_SINGLETON_SRC} ${SMDATA_ALL_ACTORS_SRC}
        ${SMDATA_ALL_ARCH_SRC} ${SMDATA_ALL_DATA_SRC} ${SMDATA_ALL_RAGE_SRC}
        ${SMDATA_ALL_SCREENS_SRC} ${SMDATA_OS_SRC} ${SMDATA_FILE_TYPES_SRC})
list(FILTER SRC EXCLUDE REGEX "MovieTexture_FFMpeg|ArchHooks_Unix|InputHandler_PumpHID|LightsDriver_(stac|stac2|snek|fusion|MinimaidHID|PacDrive|gpb|HidBlueDot)|HidDevice|verstub|Backtrace|CrashHandler")
list(REMOVE_DUPLICATES SRC)
set(FULL "")
foreach(s ${SRC})
  if(IS_ABSOLUTE "${s}")
    list(APPEND FULL "${s}")
  elseif(s MATCHES "\\.(cpp|c)$")
    list(APPEND FULL "${SM_SRC_DIR}/${s}")
  endif()
endforeach()
foreach(s ArchHooks_Mobile LowLevelWindow_SDL RageSoundDriver_SDL InputHandler_SDL CCTouch)
  list(APPEND FULL "${SM_SRC_DIR}/arch/Mobile/${s}.cpp")
endforeach()
list(APPEND FULL "${SM_GENERATED_SRC_DIR}/verstub.cpp")

if(ANDROID)
  add_library(ccmania SHARED ${FULL} android_main.cpp)
  set_target_properties(ccmania PROPERTIES OUTPUT_NAME main)  # SDLActivity loads libmain.so
elseif(CC_IOS)
  add_executable(ccmania MACOSX_BUNDLE ${FULL} ios_main.mm)
  set_target_properties(ccmania PROPERTIES MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_LIST_DIR}/Info.plist.in")
else()
  add_executable(ccmania ${FULL} pc_main.cpp)
endif()
set_target_properties(ccmania PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS ON)
target_compile_definitions(ccmania PRIVATE CC_MOBILE GLEW_NO_GLU UNIX HAVE_LIBPTHREAD RELEASE)
if(CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64")
  target_compile_definitions(ccmania PRIVATE CPU_X86_64)
else()
  target_compile_definitions(ccmania PRIVATE CPU_AARCH64)
endif()
target_compile_options(ccmania PRIVATE -w)
target_include_directories(ccmania PRIVATE "${SM_SRC_DIR}" "${SM_SRC_DIR}/arch" "${SM_SRC_DIR}/archutils/Unix"
  "${SM_GENERATED_SRC_DIR}" "${SM_EXTERN_DIR}" "${CC_SDL_DIR}/include")
set(LIBS lua-5.1 miniz mad pcre glew tomcrypt tommath stb_image stb_image_write zlib jsoncpp
         vorbisfile vorbis ogg ixwebsocket gl4es)
if(ANDROID)
  target_link_libraries(ccmania PRIVATE ${LIBS} SDL2 android log dl m z)
elseif(CC_IOS)
  target_link_libraries(ccmania PRIVATE ${LIBS} SDL2main SDL2-static)
  # SDL2 has no UIScene support, and iOS 27 stops apps linked against its own SDK that
  # lack it. Recording the iOS 18 SDK keeps UIKit's older app lifecycle.
  target_link_options(ccmania PRIVATE "LINKER:-platform_version,ios,${CMAKE_OSX_DEPLOYMENT_TARGET},18.0")
else()
  target_link_libraries(ccmania PRIVATE ${LIBS} SDL2-static)
endif()

if(CC_IOS)
  foreach(t ccmania glew)
    target_compile_options(${t} PRIVATE -include "${CMAKE_CURRENT_LIST_DIR}/cc_gl_mangle.h")
  endforeach()
endif()
