First Linux build of CCMania++. Native, no Wine.

**How to run:** extract it into your home folder, run `./check-linux.sh`, then `./CCMania++.sh`. `./add-to-app-menu.sh` puts it in your app menu.

**What's in it**
- The same game as Mac Beta 25.2.0: NotITG mod support, the Cutthroat Carnivore theme and noteskins, and the Top 20 charts
- If you already use ITGmania, your settings, mappings, profiles and songs come over from `~/.itgmania` automatically. Your original install isn't changed.

**Needs** 64-bit Intel/AMD and glibc 2.34 or newer: Ubuntu 22.04+, Mint 21+, Debian 12+, Fedora 35+, or current Arch.

**Known gaps**
- Tested on Ubuntu 24.04 with a virtual display. It hasn't been run on a real graphics card or with a dance pad yet, and other distros are covered by library version, not by a test on each one.
- GrooveStats, BoogieStats and Arrow Cloud logins haven't been tested from Linux.
- No ARM build yet.
- Not every NotITG effect matches NotITG exactly yet (same list as Mac).

Report bugs in #ccmania++ on Discord with what `./check-linux.sh` prints.
