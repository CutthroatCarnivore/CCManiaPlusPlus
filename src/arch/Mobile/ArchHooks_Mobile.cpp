#include "ArchHooks_Mobile.h"

#include <SDL.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>

#include "RageFile.h"
#include "RageFileManager.h"
#include "RageLog.h"

static const char* const kDirs[] = {
    "Announcers", "BGAnimations", "BackgroundEffects", "BackgroundTransitions",
    "Cache",      "CDTitles",     "Characters",        "Courses",
    "Downloads",  "Logs",         "NoteSkins",         "Packages",
    "Save",       "Screenshots",  "Songs",             "RandomMovies",
    "Themes",     "CCFreestyle"};

static std::string Env(const char* n, const std::string& sDefault) {
  const char* v = std::getenv(n);
  return v && *v ? v : sDefault;
}

void ArchHooks_Mobile::Init() {
  if (!SDL_WasInit(SDL_INIT_VIDEO)) {
    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER);
  }
  SDL_DisableScreenSaver();
}

void ArchHooks_Mobile::DumpDebugInfo() {
  LOG->Info(
      "Mobile: %s, %d cores, %d MB RAM", SDL_GetPlatform(), SDL_GetCPUCount(),
      SDL_GetSystemRAM());
}

float ArchHooks_Mobile::GetDisplayAspectRatio() {
  SDL_DisplayMode m;
  if (SDL_GetCurrentDisplayMode(0, &m) != 0 || m.w <= 0 || m.h <= 0)
    return 16.0f / 9;
  // The game is always played in landscape.
  return static_cast<float>(std::max(m.w, m.h)) / std::min(m.w, m.h);
}

int64_t ArchHooks::GetSystemTimeInMicroseconds() {
  timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return int64_t(ts.tv_sec) * 1000000 + int64_t(ts.tv_nsec) / 1000;
}

void ArchHooks::MountInitialFilesystems(const std::string& sDirOfExecutable) {
  const std::string sData = Env("CC_MOBILE_DATA", sDirOfExecutable);
  const std::string sZip = Env("CC_MOBILE_ZIP", "");
  if (!sZip.empty()) {  // Android: the game files stay inside the APK
    const size_t n = sZip.rfind('/');
    FILEMAN->Mount("dirro", sZip.substr(0, n), "/cc_apk");
    FILEMAN->Mount("zip", "/cc_apk" + sZip.substr(n), "/");
  }
  if (sZip.empty()) FILEMAN->Mount("dirro", sData, "/");
  // The writable folder: on iOS the app's folder in Files, on Android
  // Android/data/<app>/files. New songs and noteskins are dropped in here.
  const std::string sHome = Env("CC_MOBILE_HOME", sDirOfExecutable);
  // First launch: start from the settings that ship with the game.
  mkdir((sHome + "/Save").c_str(), 0755);
  for (const char* f : {"Preferences.ini", "ThemePrefs.ini"}) {
    const std::string sTo = sHome + "/Save/" + f;
    RageFile in;
    std::string sBuf;
    if (access(sTo.c_str(), F_OK) == 0 || !in.Open(std::string("/Save/") + f)) continue;
    if (in.Read(sBuf, in.GetFileSize()) <= 0) continue;
    if (FILE* out = fopen(sTo.c_str(), "wb")) {
      fwrite(sBuf.data(), 1, sBuf.size(), out);
      fclose(out);
    }
  }
  for (const char* d : kDirs) {
    mkdir((sHome + "/" + d).c_str(), 0755);
    FILEMAN->Mount("dir", sHome + "/" + d, std::string("/") + d);
  }
}

void ArchHooks::MountUserFilesystems(const std::string&) {}

std::string ArchHooks::GetPreferredLanguage() {
  std::string locale;

  if (getenv("LANG") && strlen(getenv("LANG")) >= 5) {
    locale = getenv("LANG");
    std::string region = locale.substr(3, 2);
    locale = locale.substr(0, 2);

    if (locale == "zh") {
      if (region == "CN" || region == "SG") {
        locale = "zh-Hans";
      } else if (region == "HK" || region == "TW") {
        locale = "zh-Hant";
      }
    }
  } else {
    LOG->Warn("Unable to determine system language. Using English.");
    locale = "en";
  }

  return locale;
}

// No separate crash window on phones: the reason goes to the system log.
namespace CrashHandler {
void ForceCrash(const char* reason) {
  SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION, "CCMania++ crash: %s", reason);
  std::abort();
}
void ForceDeadlock(std::string reason, uint64_t) {
  ForceCrash(reason.c_str());
}
}  // namespace CrashHandler
