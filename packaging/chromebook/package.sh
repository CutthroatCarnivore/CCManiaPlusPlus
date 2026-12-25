#!/bin/bash
# package.sh <itgmania> <ccmania-touch> <game folder> <out dir> <deb|rpm>
set -eu
HERE="$(cd "$(dirname "$0")" && pwd)"; V=1.0
R=$(mktemp -d); A="$R/opt/ccmaniaplusplus"
mkdir -p "$A" "$R/usr/bin" "$R/usr/share/applications" "$R/usr/share/icons/hicolor/256x256/apps" "$4"
tar -C "$3" -c --exclude=./Logs --exclude=./Cache --exclude=./Screenshots --exclude=./Packages \
  --exclude=./Portable.ini --exclude=./itgmania --exclude=./README.txt --exclude='./*.sh' --exclude='./WHATS*' . | tar -C "$A" -x
install -m755 "$1" "$A/itgmania"; install -m755 "$2" "$A/ccmania-touch"; strip "$A/itgmania" "$A/ccmania-touch"
install -m755 "$HERE/ccmania" "$R/usr/bin/ccmania"
install -m644 "$HERE"/*.desktop "$R/usr/share/applications/"
install -m644 "$3/Data/ccmania.png" "$R/usr/share/icons/hicolor/256x256/apps/ccmania.png"
chmod -R u+rwX,go+rX,go-w "$R"
DESC="Dance game with NotITG mod charts, by Cutthroat Carnivore"
if [ "$5" = deb ]; then
  ARCH=$(dpkg --print-architecture); SIZE=$(du -sk "$R" | cut -f1); mkdir "$R/DEBIAN"
  cat > "$R/DEBIAN/control" <<C
Package: ccmaniaplusplus
Version: $V
Architecture: $ARCH
Maintainer: Cutthroat Carnivore <notajbrant@users.noreply.github.com>
Installed-Size: $SIZE
Depends: libc6 (>= 2.36), libstdc++6, libgcc-s1, libgtk-3-0t64 | libgtk-3-0, libgdk-pixbuf-2.0-0, libglib2.0-0t64 | libglib2.0-0, libgl1, libglx0, libopengl0, libglu1-mesa, libegl1, libgles2, libgl1-mesa-dri, libpulse0, libasound2t64 | libasound2, libudev1, libx11-6, libxext6, libxtst6, libxrandr2, libxinerama1, libxcursor1, libxi6, libxfixes3, libxss1, libxkbcommon0
Section: games
Priority: optional
Homepage: https://github.com/CutthroatCarnivore/CCManiaPlusPlus
Description: $DESC
 ITGmania with NotITG modfile support, the Cutthroat Carnivore theme and
 noteskins, and the CCMania++ Top 20 charts. Includes a touchscreen version.
C
  dpkg-deb --root-owner-group -Zgzip -z1 -b "$R" "$4/CCManiaPlusPlus-ChromebookBeta1-$ARCH.deb"
else
  T=$(mktemp -d)
  cat > "$T/c.spec" <<C
%global debug_package %{nil}
%global __os_install_post %{nil}
%global _build_id_links none
%define _binary_payload w1.gzdio
Name: ccmaniaplusplus
Version: $V
Release: 1
Summary: $DESC
License: GPL-3.0-or-later
URL: https://github.com/CutthroatCarnivore/CCManiaPlusPlus
Requires: libEGL.so.1()(64bit) libGLESv2.so.2()(64bit) libXi.so.6()(64bit) libXcursor.so.1()(64bit) libXfixes.so.3()(64bit) libXss.so.1()(64bit) mesa-dri-drivers
%description
ITGmania with NotITG modfile support, the Cutthroat Carnivore theme and noteskins,
and the CCMania++ Top 20 charts. Includes a touchscreen version.
%install
mkdir -p %{buildroot}; cp -a $R/. %{buildroot}/
%files
%defattr(-,root,root)
/opt/ccmaniaplusplus
/usr/bin/ccmania
/usr/share/applications/ccmania.desktop
/usr/share/applications/ccmania-touch.desktop
/usr/share/icons/hicolor/256x256/apps/ccmania.png
C
  rpmbuild -bb --define "_topdir $T" "$T/c.spec" >"$T/log" 2>&1 || { tail -30 "$T/log"; exit 1; }
  mv "$T"/RPMS/*/*.rpm "$4/CCManiaPlusPlus-ChromebookBeta1-fedora-$(uname -m).rpm"
fi
ls -la "$4"
