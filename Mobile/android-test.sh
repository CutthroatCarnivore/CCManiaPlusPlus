#!/bin/bash
# Boots the APK on an emulator and plays a song by touch, saving screenshots to shots/.
mkdir -p shots; P=com.cutthroatcarnivore.ccmania
adb install -r app-release.apk || exit 1
adb shell settings put secure immersive_mode_confirmations confirmed
adb logcat -c
adb shell am start -n $P/.MainActivity
shot() { adb exec-out screencap -p > "shots/$1.png"; }
tap() { adb shell input tap "$1" "$2"; }
for i in 1 2 3 4 5 6; do sleep 20; shot "boot$i"; done
adb shell wm size
# Pixel 6 in landscape: 2400x1080. Tap the middle = Start.
for i in 1 2 3 4 5 6 7 8; do tap 1200 540; sleep 8; shot "nav$i"; done
for i in 1 2 3; do sleep 10; for x in 300 900 1500 2100; do tap $x 900; done; shot "play$i"; done
adb logcat -d > shots/logcat.txt
adb pull /sdcard/Android/data/$P/files/Logs shots/Logs || true
adb shell pidof $P && echo STILL RUNNING
echo "--- app log"; grep -E "F DEBUG|FORTIFY|E SDL|F libc|AndroidRuntime" shots/logcat.txt | cut -c1-220 | head -60
echo "--- game log"; tail -40 shots/Logs/log.txt 2>/dev/null
