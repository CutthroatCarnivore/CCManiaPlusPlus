#!/bin/bash
# Boots the APK on an emulator and plays a song by touch, saving screenshots to shots/.
mkdir -p shots; P=com.cutthroatcarnivore.ccmania
adb install -r app-release.apk || exit 1
adb shell settings put secure immersive_mode_confirmations confirmed
adb logcat -c
adb shell am start -n $P/.MainActivity
shot() { adb exec-out screencap -p > "shots/$1.png"; }
D=/sdcard/Android/data/$P/files
for i in 1 2 3; do sleep 15; shot "boot$i"; done
# Second start: the player plays (CCMania++ autoplays by default) and the built-in test
# fingers tap through the menus and over the four columns.
adb shell am force-stop $P
adb shell "echo off > $D/Save/CC_Autoplay.txt; touch $D/cc_test_taps"
adb shell am start -n $P/.MainActivity
for i in $(seq 1 16); do sleep 12; shot "play$(printf %02d $i)"; done
adb logcat -d > shots/logcat.txt
adb pull /sdcard/Android/data/$P/files/Logs shots/Logs || true
adb shell pidof $P && echo STILL RUNNING
echo "--- app log"; grep -E "F DEBUG|FORTIFY|E SDL|F libc|AndroidRuntime" shots/logcat.txt | cut -c1-220 | head -60
echo "--- game log"; tail -40 shots/Logs/log.txt 2>/dev/null
