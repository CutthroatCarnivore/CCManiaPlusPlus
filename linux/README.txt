CCMania++ Beta 1 for Linux, by Cutthroat Carnivore
==================================================

ITGmania with NotITG modfile support, the Cutthroat Carnivore theme and noteskins,
and the CCMania++ Top 20 charts, ready to play. No separate installs.

What you need
- 64-bit Intel or AMD (x86_64). ARM isn't supported yet.
- glibc 2.34 or newer: Ubuntu 22.04+, Linux Mint 21+, Debian 12+, Fedora 35+,
  and current Arch and openSUSE Tumbleweed.
- A working OpenGL driver. X11, or Wayland with XWayland.
- About 1.2 GB of disk space and at least 4 GB of RAM. Close your browser first on a 4 GB computer.

How to run
1. Extract it somewhere you own, like your home folder.
2. Open a terminal in the CCManiaPlusPlus folder and run:  ./check-linux.sh
   It changes nothing. If a library is missing, it prints the install command for your distro.
3. Start the game:  ./CCMania++.sh
4. Want it in your app menu?  ./add-to-app-menu.sh

Good to know
- Autoplay is ON by default (for broken pads and anyone who can't hit every arrow).
  Dance on your pad anyway: your real steps count for calories, autoplay's don't.
  Autoplay scores are never saved or submitted, and the results screen says AUTOPLAY.
  To play for real: Settings > Tweak Hub > Autoplay > Off (sticks), or F8 during a song (that session).
- It starts in a 1280x720 window.
- Running slow? Turn effects off in Settings > Tweak Hub.
- Already use ITGmania on this computer (~/.itgmania)? CCMania++ copies your settings, offset,
  mappings and profiles from it on every launch and adds its songs. Your normal ITGmania is
  never changed. To turn that off, put an empty file named cc_no_import.txt in the Save folder.
- To add songs or NotITG packs, drop the pack folder into Songs and restart.

Score sites
- GrooveStats, BoogieStats and Arrow Cloud are built in. Autoplay and seek-bar practice runs are never sent.
- Arrow Cloud: make a free account at arrowcloud.dance, then on song select press Left + Right,
  pick Arrow Cloud Login and scan the QR code. One time per profile.

Bugs
- Report them in #ccmania++ on the Cutthroat Carnivore Discord. Include what ./check-linux.sh
  prints, the song name and a screenshot. Logs are in the Logs folder.

Source code: https://github.com/CutthroatCarnivore/CCManiaPlusPlus/tree/windows-beta1 (GPL-3.0)

Built on ITGmania (https://github.com/itgmania/itgmania), which builds on StepMania.
CCMania++ is a fan project. It is not made by or affiliated with the ITGmania,
StepMania or NotITG teams.
