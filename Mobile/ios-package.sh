#!/bin/zsh
# Packs build-ios/ccmania.app into an app with its game files, and an unsigned .ipa.
#   ios-package.sh <work folder with build-ios/ and game/Game/> <repo>
set -e
W=$1; R=$2; cd "$W"
rm -rf stage; mkdir -p stage/Payload/CCMania.app; A="$W/stage/Payload/CCMania.app"
cp build-ios/ccmania.app/ccmania "$A/ccmania"; strip -x "$A/ccmania"
cp "$R/Mobile/Info.plist.in" "$A/Info.plist"; plutil -convert binary1 "$A/Info.plist"
cp "$R"/Mobile/ios/*.png "$A/"
if [ ! -f game/Game.zip ]; then (cd game/Game && find . \( -name '._*' -o -name .DS_Store \) -delete && zip -0qr ../Game.zip .); fi
cp -c game/Game.zip "$A/Game.zip" 2>/dev/null || cp game/Game.zip "$A/Game.zip"
find stage \( -name '._*' -o -name .DS_Store \) -delete; xattr -cr stage
rm -f CCMania.ipa; (cd stage && zip -qr -1 ../CCMania.ipa Payload)
ls -la CCMania.ipa
