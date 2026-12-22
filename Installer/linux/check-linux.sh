#!/usr/bin/env bash
# CCMania++ Linux compatibility check. Changes nothing. Paste the output in #ccmania++ if you need help.
cd "$(dirname "$(readlink -f "${BASH_SOURCE[0]}")")" || exit 1
bad=0
ok()   { printf '  OK    %s\n' "$1"; }
fail() { printf '  FIX   %s\n' "$1"; bad=1; }
note() { printf '  NOTE  %s\n' "$1"; }

echo "CCMania++ $(sed -n 's/^Version=/Beta /p' CCMANIA_BUILD.txt) - Linux check"
. /etc/os-release 2>/dev/null
echo "  Distro: ${PRETTY_NAME:-unknown} | Kernel: $(uname -r) | Desktop: ${XDG_CURRENT_DESKTOP:-?} (${XDG_SESSION_TYPE:-?})"
echo "  CPU: $(sed -n 's/^model name[^:]*: //p' /proc/cpuinfo | head -1)"

if [ "$(uname -m)" = x86_64 ]; then ok "64-bit Intel/AMD"; else fail "this build needs x86_64, this computer is $(uname -m)"; fi

need=2.34
have="$(getconf GNU_LIBC_VERSION 2>/dev/null | awk '{print $2}')"
if [ -n "$have" ] && [ "$(printf '%s\n%s\n' "$need" "$have" | sort -V | head -1)" = "$need" ]; then ok "glibc $have (needs $need or newer)"
else fail "glibc ${have:-not found}; this build needs $need or newer. Update your distro."; fi

missing="$(ldd ./itgmania 2>/dev/null | awk '/not found/{print $1}' | sort -u)"
if [ -z "$missing" ]; then ok "all libraries installed"
else
  fail "missing libraries: $(echo $missing)"
  case " ${ID:-} ${ID_LIKE:-} " in
    *fedora*|*rhel*) echo "        sudo dnf install gdk-pixbuf2 gtk3 mesa-libGLU libglvnd-glx libglvnd-opengl libXinerama libXtst libXrandr pulseaudio-libs" ;;
    *debian*|*ubuntu*) echo "        sudo apt install libgdk-pixbuf-2.0-0 libgl1 libglu1-mesa libopengl0 libglx0 libgtk-3-0 libxinerama1 libxtst6 libxrandr2 libpulse0 libudev1" ;;
    *arch*) echo "        sudo pacman -S mesa glu libglvnd gtk3 gdk-pixbuf2 libxinerama libxtst libxrandr libpulse" ;;
    *suse*) echo "        sudo zypper install libgtk-3-0 libgdk_pixbuf-2_0-0 libGLU1 libglvnd libXinerama1 libXtst6 libXrandr2 libpulse0" ;;
    *) echo "        install them with your package manager" ;;
  esac
fi

if [ -n "${DISPLAY:-}" ]; then ok "X11 display $DISPLAY"; else fail "no X11 display. On Wayland, install/enable XWayland."; fi
if command -v glxinfo >/dev/null 2>&1; then
  r="$(glxinfo -B 2>/dev/null | sed -n 's/^ *OpenGL renderer string: //p')"
  case "$r" in *llvmpipe*|*softpipe*) note "graphics are running on the CPU ($r). It will be slow until your GPU driver works." ;;
    "") note "couldn't read the OpenGL driver" ;; *) ok "GPU: $r" ;; esac
else note "install glxinfo (mesa-utils / glx-utils) to see your GPU here"; fi

if [ -w Save ]; then ok "folder is writable"; else fail "folder isn't writable. Move it to your home folder."; fi
if [ -x itgmania ]; then ok "game file is executable"; else fail "run: chmod +x itgmania CCMania++.sh"; fi
if ls /dev/input/js* /dev/input/event* >/dev/null 2>&1; then ok "input devices present"; else note "no input devices visible"; fi
echo
if [ $bad = 0 ]; then echo "Good to go: ./CCMania++.sh"; else echo "Do the FIX lines above, then run this again."; fi
exit $bad
