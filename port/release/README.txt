Battery Check for today's Windows and Linux
===========================================

This is only the program. You need your own copy of the game (Orange Games for
Stibat, 1998). This is a fan project, not affiliated with the makers of the game.

No copy? The Internet Archive keeps an image of the CD, BATTERYCHECK.iso:

    https://archive.org/details/BATTERYCHECK

Open it and run setup\Setup.exe to install the game (on Linux with Wine). That
copy is not ours.


1. Put the files together
-------------------------

Put the program in the folder where the game is installed (the original installs
it in C:\Games\Battery). These files of the game have to be there:

    Battery.exe  Anims.j2a  Data.j2d
    Binnen.j2l   Binnen.j2t    Binnen.xm
    Rain.j2l     Raintile.j2t  Rain.xm
    Boss.j2l     Boss.j2t      Boss.xm

Or start the program anywhere else: it asks once for the folder where the game is
installed, and copies the game from there (about 7 MB). The copy is in the folder
"Game", next to your saved games. To choose again, delete that folder.

Battery.exe is not started, but the program reads things from it. The game's own
files are never changed.


2. Start it
-----------

Windows: open batterycheck.exe. It isn't signed, so Windows can warn you the
first time.

Linux: open batterycheck, or in a terminal: ./batterycheck
It is a 32-bit program and needs the 32-bit libraries of your system. "No such
file or directory" or a message that there is no window means they are missing:

    Ubuntu, Debian  sudo dpkg --add-architecture i386 && sudo apt update
                    sudo apt install libc6:i386 libx11-6:i386 libxext6:i386 \
                        libxcursor1:i386 libxi6:i386 libxfixes3:i386 \
                        libxrandr2:i386 libxss1:i386 libpulse0:i386 \
                        libdbus-1-3:i386 libvulkan1:i386 mesa-vulkan-drivers:i386

With an NVIDIA card you need the 32-bit part of NVIDIA's own driver instead of
mesa-vulkan-drivers. Other systems have the same libraries under other names.


Keys
----

    left, right        walk
    up, down           look up and down; choose in the menu
    Ctrl               jump
    Space              change a battery, press a button
    Escape             menu: save, load, stop
    Alt+Enter          full screen

With a gamepad:

    stick or cross     walk, look up and down; choose in the menu
    A                  jump; yes in the menu
    X or B             change a battery, press a button
    Start              menu
    Back               pause

Your saved games and settings are in %APPDATA%\batterycheck (Windows) or
~/.local/share/batterycheck (Linux).


Licence
-------

Based on the Battery Check decompilation by NL Retro Decomps
https://github.com/NL-Retro-Decomps/batterycheck

GPL-3.0-or-later with an attribution term under section 7(b), without any
warranty: see LICENSE and NOTICE.md. The address above has the source.
