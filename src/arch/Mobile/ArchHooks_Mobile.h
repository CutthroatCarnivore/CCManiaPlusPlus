#ifndef ARCH_HOOKS_MOBILE_H
#define ARCH_HOOKS_MOBILE_H

#include <cstdint>
#include <string>

#include "arch/ArchHooks/ArchHooks.h"

// CC fork: Android and iOS. The platform entry point (Mobile/) sets
// CC_MOBILE_DATA (read-only game files) and CC_MOBILE_HOME (writable folder).
class ArchHooks_Mobile : public ArchHooks {
 public:
  void Init() override;
  std::string GetArchName() const override { return "Mobile"; }
  void DumpDebugInfo() override;
  float GetDisplayAspectRatio() override;
};

#ifdef ARCH_HOOKS
#error "More than one ArchHooks selected!"
#endif
#define ARCH_HOOKS ArchHooks_Mobile

#endif
