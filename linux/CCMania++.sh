#!/usr/bin/env bash
# Starts CCMania++ from wherever this folder lives. Run it from a terminal if something goes wrong.
DIR="$(cd "$(dirname "$(readlink -f "${BASH_SOURCE[0]}")")" && pwd)" || exit 1
cd "$DIR" || exit 1

say() {
  printf '%s\n' "$1" >&2
  if [ ! -t 2 ]; then
    if command -v zenity >/dev/null 2>&1; then zenity --error --title="CCMania++" --text="$1" 2>/dev/null
    elif command -v kdialog >/dev/null 2>&1; then kdialog --error "$1" 2>/dev/null
    elif command -v xmessage >/dev/null 2>&1; then xmessage "$1" 2>/dev/null; fi
  fi
}

if [ "$(uname -m)" != "x86_64" ]; then
  say "This build is for 64-bit Intel/AMD (x86_64) Linux. This computer is $(uname -m)."; exit 1
fi
if [ ! -w "$DIR/Save" ]; then
  say "CCMania++ can't write to its own folder. Move it somewhere you own, like your home folder."; exit 1
fi
if ldd ./itgmania 2>&1 | grep -q "not found"; then
  say "Something CCMania++ needs is missing. Open a terminal in this folder and run: ./check-linux.sh"; exit 1
fi
exec ./itgmania "$@"
