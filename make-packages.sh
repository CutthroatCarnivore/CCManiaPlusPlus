#!/bin/bash
# Rebuilds the tested CCMania++ Beta 1 packages for Linux and Windows.
# Takes the theme, noteskins and songs from the Mac Beta 25.2.0 release zip and adds
# the tested Linux and Windows files from this folder.   usage: make-packages.sh <mac.zip> <outdir>
set -euo pipefail
KIT="$(cd "$(dirname "$0")" && pwd)"; ZIP="$(readlink -f "$1")"; OUT="$(readlink -f "$2")"
echo "698a11b94332c00aa3047ffd06d0ea222232ba23c114800f299bec1a7d22587b  $ZIP" | sha256sum -c -
for os in linux windows; do
  W="$OUT/$os"; rm -rf "$W"; mkdir -p "$W"; cd "$W"
  unzip -q "$ZIP" -x '__MACOSX/*'
  rm -rf "CCManiaPlusPlus/CCMania++.app"
  while IFS= read -r f; do [ -z "$f" ] || rm -f "CCManiaPlusPlus/$f"; done < "$KIT/$os-remove.txt"
  cp -a "$KIT/$os/." CCManiaPlusPlus/
  find CCManiaPlusPlus -type d -exec chmod 755 {} +; find CCManiaPlusPlus -type f -exec chmod 644 {} +
  if [ $os = linux ]; then
    chmod 755 CCManiaPlusPlus/itgmania CCManiaPlusPlus/*.sh
    tar --owner=0 --group=0 --numeric-owner -czf "$OUT/CCManiaPlusPlus-LinuxBeta1-x86_64.tar.gz" CCManiaPlusPlus
  else
    rm -f "$OUT/CCManiaPlusPlus-WindowsBeta1-x64.zip"; zip -q -r -6 "$OUT/CCManiaPlusPlus-WindowsBeta1-x64.zip" CCManiaPlusPlus
  fi
done
cd "$OUT"; for f in CCManiaPlusPlus-LinuxBeta1-x86_64.tar.gz CCManiaPlusPlus-WindowsBeta1-x64.zip; do sha256sum $f > $f.sha256; done
