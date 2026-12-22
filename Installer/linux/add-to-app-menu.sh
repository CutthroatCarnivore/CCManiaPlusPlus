#!/usr/bin/env bash
# Adds CCMania++ to your app menu (just for you, no sudo). Run it again if you move the folder.
# Remove it with: ./add-to-app-menu.sh --remove
DIR="$(cd "$(dirname "$(readlink -f "${BASH_SOURCE[0]}")")" && pwd)" || exit 1
APPS="${XDG_DATA_HOME:-$HOME/.local/share}/applications"
F="$APPS/ccmaniaplusplus.desktop"
if [ "${1:-}" = "--remove" ]; then rm -f "$F"; echo "Removed from the app menu."; exit 0; fi
case "$DIR" in *[\"\`\$\\%]*) echo "Move this folder to a path without quotes, \$, %, or backslashes first."; exit 1;; esac
mkdir -p "$APPS"
cat > "$F" <<D
[Desktop Entry]
Type=Application
Name=CCMania++
Comment=ITGmania that plays NotITG mod charts, by Cutthroat Carnivore
Exec="$DIR/CCMania++.sh"
Path=$DIR
Icon=$DIR/Data/ccmania.png
Terminal=false
Categories=Game;ArcadeGame;
D
chmod +x "$F"
command -v update-desktop-database >/dev/null 2>&1 && update-desktop-database "$APPS" 2>/dev/null
echo "CCMania++ is in your app menu."
