#!/bin/bash
# Runs the installed package as a normal user on a virtual screen and plays by keyboard and by touch.
set -u
O="$1"; mkdir -p "$O"; useradd -m dancer 2>/dev/null; chown dancer "$O"
cat > /tmp/run.sh <<'T'
export HOME=/home/dancer DISPLAY=:7 LIBGL_ALWAYS_SOFTWARE=1 SDL_AUDIODRIVER=dummy; O="$1"; cd "$HOME"
Xvfb :7 -screen 0 1366x768x24 >/dev/null 2>&1 & sleep 3
shot() { import -window root "$O/$1.png"; }
ccmania > "$O/desk.out" 2>&1 & P=$!
sleep 40; shot desk0
for i in 1 2 3 4 5 6 7 8; do xdotool key --delay 120 Return; sleep 7; shot desk$i; done
sleep 15; shot desk9
kill -0 $P && echo "DESKTOP STILL RUNNING"; kill $P; sleep 3; kill -9 $P 2>/dev/null
cp CCMania/Logs/log.txt "$O/desk-log.txt"; ls -la CCMania
T=.local/share/ccmania-touch; mkdir -p $T/Save; touch $T/cc_test_taps; echo off > $T/Save/CC_Autoplay.txt
ccmania --touch > "$O/touch.out" 2>&1 & P=$!
for i in 1 2 3 4 5 6 7 8; do sleep 14; shot touch$i; done
kill -0 $P && echo "TOUCH STILL RUNNING"; kill -9 $P
cp $T/Logs/log.txt "$O/touch-log.txt"
T
chmod +x /tmp/run.sh; su dancer -s /bin/bash -c "/tmp/run.sh $O"
