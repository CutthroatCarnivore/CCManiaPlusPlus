/* CC fork (12/22/2026): keep the Linux build runnable on older distros.
 * Compiling on glibc 2.38+ pulls in newer versions of a few plain C functions,
 * and the game then refuses to start on anything older (Ubuntu 22.04, Debian 12,
 * Mint 21, RHEL 9). These forward to the versions every glibc has.
 * Linked with --wrap for the math ones; see WITH_OLD_GLIBC in src/CMakeLists.txt. */
#undef _GNU_SOURCE
#undef _ISOC2X_SOURCE
#include <features.h>
#include <stdarg.h>
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <sys/random.h>

#if defined(__linux__) && defined(__GLIBC__) && defined(__x86_64__)
extern long old_strtol(const char*, char**, int);
extern unsigned long old_strtoul(const char*, char**, int);
extern long long old_strtoll(const char*, char**, int);
extern unsigned long long old_strtoull(const char*, char**, int);
extern int old_vsscanf(const char*, const char*, va_list);
extern double old_fmod(double, double);
extern float old_fmodf(float, float);
extern double old_hypot(double, double);
__asm__(".symver old_strtol,strtol@GLIBC_2.2.5");
__asm__(".symver old_strtoul,strtoul@GLIBC_2.2.5");
__asm__(".symver old_strtoll,strtoll@GLIBC_2.2.5");
__asm__(".symver old_strtoull,strtoull@GLIBC_2.2.5");
__asm__(".symver old_vsscanf,__isoc99_vsscanf@GLIBC_2.7");
__asm__(".symver old_fmod,fmod@GLIBC_2.2.5");
__asm__(".symver old_fmodf,fmodf@GLIBC_2.2.5");
__asm__(".symver old_hypot,hypot@GLIBC_2.2.5");

long __isoc23_strtol(const char* s, char** e, int b) { return old_strtol(s, e, b); }
unsigned long __isoc23_strtoul(const char* s, char** e, int b) { return old_strtoul(s, e, b); }
long long __isoc23_strtoll(const char* s, char** e, int b) { return old_strtoll(s, e, b); }
unsigned long long __isoc23_strtoull(const char* s, char** e, int b) { return old_strtoull(s, e, b); }
int __isoc23_sscanf(const char* s, const char* f, ...) {
  va_list ap;
  va_start(ap, f);
  const int r = old_vsscanf(s, f, ap);
  va_end(ap);
  return r;
}
double __wrap_fmod(double a, double b) { return old_fmod(a, b); }
float __wrap_fmodf(float a, float b) { return old_fmodf(a, b); }
double __wrap_hypot(double a, double b) { return old_hypot(a, b); }

/* glibc 2.36+, used by std::random_device in the static libstdc++. */
unsigned int arc4random(void) {
  unsigned int v;
  ssize_t n;
  do {
    n = getrandom(&v, sizeof v, 0);
  } while (n < 0 && errno == EINTR);
  if (n != (ssize_t)sizeof v) abort();
  return v;
}
#endif
