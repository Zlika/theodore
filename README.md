[:gb:](https://github.com/Zlika/theodore/blob/master/README.md)
[:fr:](https://github.com/Zlika/theodore/blob/master/README-FR.md)

Theodore - Thomson MO/TO emulator
====================================

[![CI](https://github.com/Zlika/theodore/actions/workflows/compilation.yml/badge.svg)](https://github.com/Zlika/theodore/actions/workflows/compilation.yml)
[![Libretro Build Status](https://img.shields.io/badge/dynamic/json?url=https%3A%2F%2Fgit.libretro.com%2Fapi%2Fv4%2Fprojects%2F204%2Fpipelines%2Flatest%3Fref%3Dmaster&query=%24.status&label=Pipeline%20Status&logo=gitlab)](https://git.libretro.com/libretro/theodore/-/pipelines)
[![GitHub tag](https://img.shields.io/github/tag/Zlika/theodore.svg)](https://github.com/Zlika/theodore/releases)

This is a [libretro](https://github.com/libretro) core for emulation of [Thomson computers](https://en.wikipedia.org/wiki/Thomson_computers). It is based on Daniel Coulom's [DCTO8D](http://dcto8.free.fr/), [DCTO9P](http://dcto9p.free.fr/) and [DCMO5](http://dcmo5.free.fr/) emulators, and supports the following models: TO7, TO7/70, TO8, TO8D, TO9, TO9+, MO5, MO6 and also the Olivetti Prodest PC128 (a rebranded MO6 for the Italian market).

### :package: How to install

This emulator is available on the following platforms:
* RetroArch: [Install RetroArch](http://www.retroarch.com/?page=platforms), then start RetroArch and download the "theodore" core using the "Core Updater" feature.
* [Recalbox](https://www.recalbox.com/)
* [Lakka](http://www.lakka.tv/)
* [Kodi](https://kodi.tv/)
* [Batocera](https://batocera.org/)
* [RetroPie](https://retropie.org.uk/)
* [RetroBat](https://www.retrobat.ovh/)
* [Steam](https://store.steampowered.com/app/1227442/RetroArch_Theodore/)

It should be compatible with all the platforms supported by RetroArch (Android, Linux, MacOS, Raspberry Pi, Windows, Nintendo...).

### :building_construction: How to compile

Clone the repository (including the src/libretro-common submodule):
```
git clone --recurse-submodules https://github.com/Zlika/theodore.git
```
On Linux (and most other platforms):
```
make
```
You can then run the core with a libretro frontend like RetroArch:
```
retroarch -L theodore_libretro.so
```

To compile the Android version, you need the [Android NDK](https://developer.android.com/ndk/downloads/):
```
cd jni
ndk-build
```

To install the core on the Steam version of RetroArch under Linux, after building the core, copy the core file and the info file using:
```
cp theodore_libretro.so ~/.local/share/Steam/steamapps/common/RetroArch/cores/
wget -O ~/.local/share/Steam/steamapps/common/RetroArch/cores/theodore_libretro.info https://github.com/libretro/libretro-super/blob/master/dist/info/theodore_libretro.info
```
The core will then appear in the available cores.

### :video_game: Gamepad: mapping of the buttons

B => "Fire" button

Start => "Start Program". Simulates one or several keystrokes on the keyboard to start a game. This feature allows to start most games without the need for a keyboard. The key depends on the loaded media and of the current computer emulated. On MO5/MO6/TO7/TO7-70, the command used depends on the format detected for the first file of the tape (BAS => RUN", BIN => LOADM"",,R).

| Media loaded | Thomson computer | Key                 |
| ------------ | ---------------- | ------------------- |
| Floppy disk  | TO8/TO8D/TO9+    | 'B' key (BASIC 512) |
|              | TO9              | 'D' key (BASIC 128) |
|              | MO5              | RUN" + Enter        |
| Tape         | TO8/TO8D/TO9+    | 'C' key (BASIC 1.0) |
|              | TO9              | 'E' key (BASIC 1.0) |
|              | MO5/MO6/TO7      | RUN" or LOADM"",,R + Enter |
| Cartridge    | All but MO5/TO7  | '0' key             |
|              | TO7/TO7-70       | '1' key             |
|              | MO5              | Nothing (cartridges are already autostarted on MO5) |

If the game does not start, then maybe another BASIC must be used.

TO7 and TO7/70: When a cartridge is not loaded, the BASIC cartridge is automatically loaded (BASIC 1 for TO7, BASIC 128 for TO7/70).

Starting from version 3.2, Theodore includes an internal database of games with specific start sequences. If the core's option "Use game hash for autostart" is enabled and the game is present in the internal database, its specific start sequence will be used.

**Virtual keyboard feature:** Use Select button to show/hide the virtual keyboard. The transparency level of the virtual keyboard can be set in the core's options.
When the virtual keyboard is displayed, the following buttons on the gamepad can be used:
* Right/Left/Up/Down: Change focused key on the keyboard.
* B: Press the focused key. Hold the button to repeat the key automatically.
* A: Make the key "sticky" (or release it if it was already sticky). Up to 3 keys can be made sticky. All sticky keys are released when the virtual keyboard is hidden.
* Start: Shortcut to press the "Enter" key.
* Y: Move the keyboard in the upper or lower part of the screen.

### :keyboard: Keyboard: mapping of special keys

| Thomson keyboard | PC keyboard |
| ------------- | ------------- |
| STOP  | TAB  |
| CNT  | CTRL  |
| CAPSLOCK  | CAPSLOCK  |
| ACC  | BACKSPACE  |
| HOME  | HOME  |
| Arrows  | Arrows  |
| INS  | INSERT  |
| EFF  | DEL  |
| RAZ  | ALT  |
| F1-F5  | F1-F5  |
| F6-F10  | SHIFT+F1-F5  |
| Yellow key (MO5) | Left SHIFT |
| BASIC (MO5/MO6) | Right SHIFT |

RetroArch already uses lots of keyboard shortcuts for its own need that interfere with the core's keyboard emulation. To avoid this problem, configure RetroArch with a "Hotkey", as indicated in [Introduction to Hotkeys](https://docs.libretro.com/guides/retroarch-keyboard-controls/#introduction-to-hotkeys), and/or use the "Game Focus" mode (toggle with "Scroll Lock" key).

### :floppy_disk: File formats

The emulator can read the following file formats: *.fd and *.sap (floppy disks), *.k7 (tapes), *.m7/*.m5 and *.rom (cartridges).

### :repeat: Multi-disk / multi-tape games

For games distributed on several floppy disks or cassettes, create a `.m3u` text file listing the media files (one per line, relative or absolute paths) and load this file instead of the media files:
```
#EXTM3U
#EXTINF:0,Disk 1 - boot
blue-label_disk1.fd
#EXTINF:0,Disk 2 - data
blue-label_disk2.fd
```
When the game asks for the next disk/tape, open the frontend's disc control menu (in RetroArch: Quick Menu → "Disc Control"), eject the current media, select the next one in the list (or use "Load New Disc" to browse any file) and insert it.
The labels of the `#EXTINF` lines (if any) are displayed in the disc selection menu.

Some games also need several media types at the same time, e.g. a Memo7 cartridge (replacing the BASIC cartridge) plus a tape. Create a `.m3u` file listing all the media files: the first one is used as the "main" media (autostart) and the first file of each other media type is automatically loaded in the corresponding slot of the machine (cartridge, tape recorder, floppy disk drive):
```
#EXTM3U
#EXTINF:0,Game tape
enigmatika.k7
#EXTINF:0,Memo7 cartridge
memo7.rom
```
Ejecting/inserting a media in the disc control menu only affects the slot of the selected media type: swapping the tape does not eject the cartridge and vice-versa.

### :computer: Thomson models

By default, the core tries to guess the required Thomson model based on the name of the file loaded (e.g. saphir_to8.fd will switch to TO8, pulsar_mo5.k7 will switch to MO5 and so on). The fallback is to emulate a TO8 computer. Using the "Thomson model" option you can force the emulation of a particular model, or use "Auto" for the default "best guess" behavior.

### :rewind: Save states & Rewind

The emulator supports libretro's "save state" feature. Under RetroArch, use the following keys: F2 (save state), F4 (load state), F6/F7 (change state slot). Under Recalbox, use the following buttons: Hotkey + Y (save state), Hotkey + X (load state), Hotkey + "Up/Down Arrow" (change state slot).
The emulator also supports libretro's "rewind" feature. Under RetroArch, press and hold the "R" key. Under Recalbox, press and hold the HotKey button and the "Left Arrow".

### :innocent: Cheat codes

The emulator is compatible with RetroArch's cheat codes feature (cf. [Cheat code searching creation interface](https://www.libretro.com/index.php/upcoming-retroarch-1-7-4-cheat-code-searchingcreation-interface-with-rumble-features/)).

The [libretro-database-thomson](https://github.com/Zlika/libretro-database-thomson) repository includes cheat codes for some Thomson games.

### :beetle: Disassembler / Debugger

A simple disassembler / debugger is available. It requires the use of the command-line, and then is not available on platforms where the standard input & output are not (easily) available.
The core must be compiled with the "DASM=1" option to enable this feature (binaries produced by the libretro buildbot does not enable this feature, so you have to compile the core by yourself).
```
make DASM=1
```
RetroArch must then be launched from the command-line:
```
retroarch -L theodore_libretro.so /path/to/game
```
Then open the RetroArch menu and enable the core's option "Interactive disassembler".
From the command-line, the following commands are then available:
* Press `Enter` key: step-by-step debugging. The following data is printed at each step: current address (value of the Program Counter register), executed instruction, current value of the CPU's registers.
* `trace` or `t`: switch to "trace" mode. The core will print each instruction executed without any stop (except if a breakpoint is met).
* `run` or `r`: switch to "run" mode. The core will run the instructions without printing them and without any stop (except if a breakpoint is met).
* `exit` or `quit` or `q`: exit the disassembler/debugger.
* `bp clear`: clear all the breakpoints.
* `bp list`: print the list of the currently defined breakpoints.
* `bp pc xxxx` (with xxxx an hexadecimal number): add a breakpoint at for the given Program Counter value.
* `bp read xxxx` (with xxxx an hexadecimal number): add a breakpoint when the emulator reads memory at the given address.
* `bp write xxxx` (with xxxx an hexadecimal number): add a breakpoint when the emulator writes memory at the given address.
* `read xxxx` (with xxxx an hexadecimal number): read the value at the given memory address.
* `write xxxx yy` (with xxxx and yy hexadecimal numbers): write the value yy at memory address xxxx.

Another core's option, "Break on illegal opcode", allows to break and enter step-by-step debugging when an illegal opcode is met.

On platforms where the core has no console attached (e.g. Windows), the debugger can instead exchange its commands and outputs with a TCP client, by compiling the core with the "DBG_TCP=1" option (in addition to "DASM=1"):
```
make DASM=1 DBG_TCP=1
```
The core then waits for commands on `tcp://127.0.0.1:6809`: connect with any TCP client (e.g. `telnet 127.0.0.1 6809` or netcat) and use the same commands as above.
When the debugger needs user input (step-by-step mode, breakpoints), the emulator blocks until a TCP client is connected, similarly to the console version which waits for a command on the standard input: this allows to debug from the very first executed instructions. The connection request is shown on the console before any debugger output,
```
Theodore debugger waiting TCP connection on port 6809...
```
and the first instructions are then displayed on the client once it is connected. If the client disconnects, the emulator waits for a new connection again.
The listening port defaults to 6809 and can be changed at compile time with the "DBG_TCP_PORT" make option, which defines the "THEODORE_DBG_TCP_PORT" compilation symbol:
```
make DASM=1 DBG_TCP=1 DBG_TCP_PORT=7000
```
The debugger then waits for connections on `tcp://127.0.0.1:7000`.
