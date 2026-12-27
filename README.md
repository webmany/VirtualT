# VirtualT

VirtualT emulates the Tandy TRS-80 Model 100, Tandy 102, Tandy 200,
NEC PC-8201A, PC-8300, Kyotronic KC-85 and Olivetti M10 laptops, with an IDE, assembler,
debugger, peripheral emulation and a socket interface for remote control.
It was written by Ken Pettit; version 1.7 (2015) is the last upstream
release, and this fork is version 1.8.5. The full manual is in [doc/](doc/) and the change history in
[release.txt](release.txt).

This fork keeps VirtualT building and running on current Linux (X11 and
Wayland), macOS and Windows and adds REX# support.

## Download

The [releases page](https://github.com/webmany/VirtualT/releases) has:

- `VirtualT-1.8.5-macos-universal.zip`: macOS 11 or later, Apple silicon
  and Intel;
- `VirtualT-1.8.5-windows-x64-setup.exe` and
  `VirtualT-1.8.5-windows-x86-setup.exe`: installers for 64-bit and 32-bit
  Windows, tested on Windows 10;
- `VirtualT-1.8.5-windows-x64.zip` and `VirtualT-1.8.5-windows-x86.zip`:
  the same Windows programs without an installer.

The Windows installer needs no administrator rights: it installs VirtualT
for you in `%LOCALAPPDATA%\Programs\VirtualT`, which is also where
VirtualT keeps its emulation files, adds a Start menu shortcut (and, if
you like, a desktop one) and can be removed from Installed apps. Its
uninstaller asks before deleting your emulation files.

Each .zip holds `virtualt`, `vt_client` and the `ROMs` folder; all three also
have the `tdock` folder (see [TDock VGA](#tdock-vga)). Unzip it and
start VirtualT from that folder, since VirtualT keeps its ROM, RAM and
flash files in the folder it is started from:

```bash
cd VirtualT-1.8.5-macos-universal
./virtualt
```

The macOS binaries are ad-hoc signed, not notarized. If macOS blocks them
after the download, clear the quarantine flag once:

```bash
xattr -dr com.apple.quarantine VirtualT-1.8.5-macos-universal
```

The Windows programs and installers aren't signed either, so Windows
SmartScreen may warn on first start (More info, then Run anyway).

On Linux, build from source (below).

## Changes in this fork

- **Several copies at once**: each running copy keeps its own memory files
  and settings. See *Running several copies at once* below.
- **Builds on current Linux** (GCC 16, FLTK 1.4): fixes for build errors
  and for bugs the newer compiler warns about. A cleanup pass fixed
  `new[]`/`delete` mismatches, variables read before being set, unchecked
  `fread` results, unterminated `strncpy` copies and misleading
  indentation across the source.
- **Builds on current macOS** (Apple clang 17, FLTK 1.4) for Apple
  silicon and Intel:
  - PowerPC and i386 support removed: the `-arch ppc -arch i386` flags,
    the old `/Developer/Tools/Rez` link and resource steps, and the
    `__POWERPC__` Mac checks in the source;
  - links with FLTK's Cocoa settings instead of the X11 libraries;
  - `make` builds for each Mac architecture (arm64, x86_64) that the FLTK
    library has, so a universal FLTK gives a universal binary; `ARCHS`
    picks one and `MACOSX_MIN` sets the oldest macOS;
  - a universal build (macOS 11 or later) is on the
    [releases page](https://github.com/webmany/VirtualT/releases).
- **REX 4.8 or 4.9** for *Create Default Flash*, chosen per model in
  Memory Options. REX 4.9 rev 260 is built in for the M100/T102, T200 and
  PC-8201, and the dialog shows which REX version a flash file holds.
- **REX# (REXsharp)** as a memory option on the M100, T102, T200,
  PC-8201 and M10. *Create Default Flash* writes REX# 2.2 b41 the way its
  installer leaves the flash. Option ROM switching now works on the M10.
- **Serial port fixes on Linux.** Received bytes were corrupted, which
  showed as "Response checksum error" when loading from a TPDD on the
  Tandy 200:
  - bit 7 was stripped after the ROM briefly selected parity;
  - status reads reported stray errors;
  - failed reads returned stale bytes;
  - an interrupt taken twice inserted a stray byte.
- **Icon and desktop launcher** for Linux (see below).
- **Disassembler: REX flash blocks.** With REX or REX# on, *Disassemble*
  lists each REX flash block that isn't blank, named from the REX
  directory ("REX 8 TS-DOS"), and disassembles it as an option ROM.
- **IDE Find history.** Searches from the Find dialog and the toolbar box
  are saved in their drop lists, most recent first.
- **IDE Undo / Redo.** Editor windows keep a full undo history (up to
  1000 steps): a run of typing, Backspace or Delete is one step. Redo is
  Ctrl+Y or Ctrl+Shift+Z (Cmd+Shift+Z on macOS), and on the Edit menu.
- **IDE Find in Files.** The Find dialog can search *All Open Files* or
  *Files in Project* (Match case and Match whole word apply). Matching
  lines are listed in the Build pane; double-click one to open the file
  at that line. Find works with only a project open.
- **Project Settings window reworked.** A list of sections (General,
  Assembler, Linker, Profiles) on the left and the selected section on the
  right; the window can be resized and its fields grow with it.
- **Project profiles.** Each target model (M100, M102, T200, PC-8201,
  KC85) has its own list of variables, one `NAME=VALUE` per line, on the
  Profiles page. A build for that model adds them to the assembler and
  linker defines, and `$(NAME)` can be used in the include, object,
  linker script, output and loader name fields, along with `$(MODEL)`,
  `$(PROJECT)` and environment variables. Profiles are saved in the
  `.prj` file as `PROFILE=model:NAME=VALUE;...` lines; older VirtualT
  versions ignore them.
- **Assembler fixes:** `#ifdef` and `#ifndef` tested the last macro
  defined instead of the name given, and a define with a value from the
  project (such as `NAME=1`) was expanded inside `#ifdef NAME`, which
  then failed with "Unexpected '1'".
- **Serial activity lights.** The status bar has two lights beside the
  key box: red while the emulated machine reads from the serial port,
  green while it writes. They work with a host port and with the built-in
  TPDD emulation.
- **Several Memory Editor windows.** *File > New Window* in the Memory
  Editor opens another, each with its own region, address and watch list.
  The first window's layout, markers and watches are the ones saved.
  Closing a Memory Editor no longer crashes with FLTK 1.4.
- **IDE Find options that did nothing now work:** *Search backward*,
  *Match whole word* and *Current Selection* (searches the selection made
  before opening Find; a multi-line selection picks it automatically).
  Backward search also finds a match at the very start of a file.
- **IDE auto-reload.** A file changed outside the IDE is reloaded. If it
  has unsaved edits, the IDE asks first; Return or Escape keeps them.
- **IDE source-level debugging.** With *Generate Debug Info* on for the
  assembler and linker, a build writes a `.dbg` file mapping addresses to
  source lines and labels. The new **Debug** menu sets breakpoints (or
  click the editor margin), runs, breaks, and steps into, over and out of
  routines a source line at a time, with run to cursor. The Debug tab
  shows the stop location, registers and stack; the Watch tab shows
  labels, registers and addresses as bytes, words, strings or hex dumps.
  Breakpoints and watches are saved in the project's `.dbs` file.
- **Faster debug monitoring.** With the IDE debugger (or another debug
  window) attached, maximum emulation speed dropped to under a third. The
  per-instruction check no longer unlocks and relocks the socket lock, and
  the socket's memory breakpoint check only runs when such breakpoints are
  set, so the slowdown is now under 2x.
- **Socket `speed` fix on macOS and Linux.** Going from `speed max` back
  to `speed 2.4` froze the emulation: the throttle target wasn't reset, so
  it waited for real time to catch up with the cycles run at max speed.
- **Windows builds with MinGW-w64.** `make WIN=64` and `make WIN=32`
  cross-compile Windows programs on macOS or Linux (see below). Fixes for
  current compilers: `src/io.h` shared its include guard with the system
  `<io.h>`, FLTK 1.4 no longer brings in `<windows.h>`, and `winspool.h`
  renamed the FX-80 printer's `ResetPrinter` method. The 64-bit build
  crashed at startup because the sound callback's address was cut to 32
  bits.
- **Disassembler crashes fixed.** Closing the Disassembler window crashed
  VirtualT, and the socket `dis` command crashed it on Windows (on Linux
  it sometimes dropped the socket connection).
- **Console CPU spin fixed on Linux and macOS.** With the socket server
  on and no console input (started from a script or a desktop launcher),
  the console thread used a full CPU core and filled the log with
  "Command line too long". It now stops reading when input ends.
- **IDE New Project without a Projects folder.** On a fresh setup, *New
  Project* failed with "Unable to create directory"; it now creates the
  missing folders.
- **IDE Find Next crash fixed.** *Find Next* or *Find Prev* before any
  search crashed; it now opens the Find dialog.
- **Built-in TPDD server fixes:**
  - *Seek* (opcode 09h) passed its offset and whence to `fseek` the wrong
    way round, so it went to the wrong place;
  - *Dir find first / find next* sent an extra blank entry after the
    last file, two replies to one request, so the client read the blank
    as the answer to its next request (a lookup by name then found
    nothing).
- **Sector access in the built-in TPDD server.** The server's window
  (*Connect to simulated NADSBox* in the serial port setup, then
  *Configure*) takes an optional disk image in the
  [dl2](https://github.com/bkw777/dl2) emulator's formats, used alongside
  the root directory's files:
  - a `.pdd1` image makes the server a TPDD1: `ZZ 08h` switches to FDC
    mode, which reads and writes logical sectors (`R`, `W`), reads ID
    sections (`A`), reports the condition (`D`) and goes back with `M1`;
    the TPDD2 version request (23h) gets no reply, as from a real TPDD1;
  - a `.pdd2` image makes it a TPDD2: the sector cache requests 30h
    (load, and write back), 31h (write into the cache) and 32h (read from
    it).
  Writes go to the image file. Format, Search ID and Write ID aren't
  emulated.
- **Keyboard:** keys typed quickly are no longer lost or garbled. Each
  change of the emulated keyboard is queued and held until the ROM's
  keyboard scan has seen it, so a quick press and release, or Shift with a
  letter, between two scans comes through. A key whose key-up never
  arrives (some automation and remote-control programs send none) is
  released after half a second instead of auto-repeating, and a shifted
  character sent as the key itself (such as `"`) is typed on its own key.
- **TDock VGA:** Ken Pettit's TDock driver and demos are in [tdock/](tdock/)
  (see below). The TDock window's *View* menu, and *Emulation > Display >
  TDock VGA* in the main window, have:
  - its own size, 1x to 4x. Before, the window took its size from the
    LCD's display size but always drew at 2x, and it set the LCD's drawing
    offsets and pixel size to its own;
  - 480x200 or 640x350. 640x350 draws the same 80x25 (or 40x25) screen
    the way an EGA text screen looks, each character in an 8x14 cell, and
    works with the existing driver.

  Both are saved in the preferences. *Emulation > Display > TDock VGA >
  Show Window* opens the TDock window before any output reaches it, or
  after it was closed. The TDock also has its own copy of
  the Model 100 font, read from the M100 ROM file (or the M102 one),
  instead of reading it from the emulated model's ROM. Closing the TDock
  window hides it until the next output to the TDock.
- **Windows serial ports above COM9.** Windows opens COM10 and above only
  as `\\.\COM10`, so VirtualT couldn't use them (USB serial adapters often
  get such numbers), and the port list only went up to COM8. Ports are
  now opened that way and the list goes up to COM32.
- **Version on the main menu.** VirtualT puts its version where the ROM's
  copyright notice was, which has room for "VirtualT 1.8" only; 1.8.1 was
  cut to "1.8." on the PC-8201. A version such as 1.8.1 now shows as 1.8
  there.
- **Wayland on Linux.** Built with an FLTK 1.4 that has Wayland support
  (as distributions package it), VirtualT runs as a native Wayland
  program on a Wayland desktop; `FLTK_BACKEND=x11` runs it through
  XWayland instead. On Wayland the debug windows open and close without
  the resize animation, which Wayland can't show (a program can't place
  its windows there), and closing them no longer saves position 0,0 over
  the one saved under X11. The app menu matches the windows to
  `virtualt.desktop` by their app ID, `virtualt`.
- **Real speed on Linux and macOS.** The throttle gave the CPU 40 ms of
  cycles per tick but waited only 25 ms between ticks, so "real speed"
  ran about 1.6 times too fast (some 3.9 MHz instead of 2.4576 MHz),
  since VirtualT 1.5. It now waits one 40 ms period per tick, on a fixed
  schedule so delays don't add up. Windows used other timing code and
  ran at the right speed.
- **Leaks.** Each socket client left its socket open after disconnecting,
  so every connection leaked one. Switching models leaked the six window
  icon images (about 100 KB) and, on Windows, a screen device context:
  `Fl::visual()` ran on every switch and FLTK never released the DC it
  took. On Windows, closing the serial port also leaked its two thread
  handles and an event, and VirtualT could hang at exit waiting for the
  serial threads.
- **Programs that draw straight to the LCD run at the right speed.** The
  LCD's 14 us busy time was measured with the host's clock, but the
  emulated CPU runs in bursts much faster than real time, so a program
  waiting for the LCD used up many times the cycles it should have. It is
  now counted in emulated cycles.
- **Timer interrupt (RST 7.5) at the right rate.** On Linux and macOS it
  came about 121 times a second, half as often as it should. It now uses
  the same period as on Windows, and lateness no longer adds up; measured
  on Linux, it comes about 242 times a second.
  On macOS that wasn't enough, since interrupts were checked only once in
  each throttle period (about 72 a second); the 1.8.5 macOS build checks
  them as often as the others do.
- **Memory and remote control fixes.** Overlong socket commands, telnet
  options, Intel HEX files, BASIC files and file names could overrun their
  buffers, and SP or PC at FFFFh could write past the emulated memory.
  `step` and `step_over` could hang the remote port; they now give up
  after about 5 seconds. Missing RamPac, ReMem and REX files start as
  empty memory without an error.

## TDock VGA

VirtualT emulates the TDock VGA, a color 80x25 screen for the Model 100
and Tandy 102 that the computer drives through its printer port. Ken
Pettit's driver for it, `TDOCK.CO` (beta, v0.1), and three demos are in
[tdock/](tdock/) with his notes ([tdock/README.txt](tdock/README.txt)).
The display size no longer has to be 2x, as his notes say. To use it on
an emulated Model 100 or Tandy 102:

1. Load `tdock.co` and the demos (`cchart.ba`, `cpall.ba`, `bkgnd.ba`)
   with *File > Load file from HD*.
2. In BASIC:

   ```
   CLEAR 256,62400
   LOADM "TDOCK"
   CALL 62400,1
   ```

3. `SCREEN 1,0` sends the screen to the TDock (`SCREEN 1,1` with the
   function key line, `SCREEN 0` back to the LCD); `WIDTH 80` or `WIDTH 40`
   sets the line length. The TDock window opens with the first output;
   its *View* menu, or *Emulation > Display > TDock VGA*, sets its size
   and 480x200 or 640x350.
4. `RUN "CCHART"` shows all 256 colors, `RUN "CPALL"` the 216-color cube,
   and `RUN "BKGND"` sets the colors by name (`help,0` lists the names).
   Run the demos after `WIDTH 80`.

## Building on Linux

Install a C/C++ compiler, make, and the development packages for FLTK
1.4 (which provides `fltk-config`), libjpeg, libpng, X11, Xft, Xinerama
and fontconfig. Then run:

```bash
make
```

This builds `virtualt` and `vt_client` in the top folder.

The same `virtualt` runs under both X11 and Wayland when FLTK 1.4 was
built with Wayland support, as distributions package it and as FLTK
builds by default on Linux. On a Wayland desktop it runs as a native
Wayland program; on an X11 desktop it uses X11. To run it through
XWayland on a Wayland desktop instead:

```bash
FLTK_BACKEND=x11 ./virtualt
```

An FLTK built without Wayland gives an X11-only VirtualT, which still
runs on a Wayland desktop through XWayland. Wayland needs no extra
packages beyond FLTK's own; see *Wayland on Linux* above for how the
debug windows behave there.

VirtualT uses the folder it is started from for its ROMs, RAM and flash
files, so run it from a folder of its own, such as `~/.virtualt`.

## Running several copies at once

Start VirtualT again while it is running and a second copy opens, titled
*Virtual T (2)*. Each copy has its own RAM, REX flash and other memory
files, and its own settings, so they don't overwrite each other:

- The first copy uses the usual settings and folder.
- Copy 2 uses the folder `instance2` inside the usual one and its own
  settings file, `virtualt-2.prefs`; copy 3 uses `instance3`, and so on.
  They start as duplicates of the first copy's saved files, and are kept
  for the next time.
- A new copy starts with the host serial port off, since a port can't be
  shared. If the remote control port is on in the settings, copy 2 uses the
  next port up. A port given with `-p` is used as it is, so give each copy
  a different one.

A copy takes the lowest number free. To choose, use `-instance`, for
example to open copy 2's files on their own:

```bash
virtualt -instance 2
```

On macOS, opening the app again only brings the running copy to the front.
Use `open -n VirtualT.app` in Terminal to start another. To start a copy
afresh, delete its `instance` folder and settings file while it is closed.

## Building on macOS

Install Xcode (or its command line tools) and FLTK, then run `make`:

```bash
brew install fltk
make
```

This builds `virtualt` and `vt_client` in the top folder, as on Linux.
`make` builds for each supported Mac architecture (arm64, x86_64) that the
FLTK library has, and says which. Homebrew's FLTK has only the Mac's own
architecture, so that build runs on Macs like the one it was built on.
`ARCHS="arm64"` (or `"x86_64"`) picks one.

### Universal build (Apple silicon and Intel)

For one binary that runs on both, build FLTK for both architectures with
its bundled image libraries, then point `make` at it:

```bash
# in the FLTK 1.4 source folder
cmake -B build -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 \
      -DCMAKE_INSTALL_PREFIX=$HOME/fltk-universal \
      -DFLTK_BUILD_TEST=OFF -DFLTK_BUILD_EXAMPLES=OFF -DFLTK_BUILD_FLUID=OFF \
      -DFLTK_BUILD_FLTK_OPTIONS=OFF -DFLTK_BUILD_SHARED_LIBS=OFF -DFLTK_BUILD_GL=OFF \
      -DFLTK_USE_SYSTEM_LIBJPEG=OFF -DFLTK_USE_SYSTEM_LIBPNG=OFF -DFLTK_USE_SYSTEM_ZLIB=OFF
cmake --build build && cmake --install build

# in VirtualT
make clean
make FLTKCONFIG=$HOME/fltk-universal/bin/fltk-config MACOSX_MIN=11.0
```

`lipo -archs virtualt` then shows `x86_64 arm64`. The binary needs only
system libraries and runs on macOS 11 or later.

Tested with Apple clang 17 and FLTK 1.4.5 on an Intel Mac with macOS 15
(the arm64 half was built but not run).

## Building for Windows (on macOS or Linux)

`make WIN=64` and `make WIN=32` cross-compile 64-bit and 32-bit
`virtualt.exe` and `vt_client.exe` with MinGW-w64. First build FLTK 1.4
with the same compiler, using a CMake toolchain file such as this one for
64-bit (for 32-bit, use `i686` in place of `x86_64`):

```cmake
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_C_COMPILER x86_64-w64-mingw32-gcc)
set(CMAKE_CXX_COMPILER x86_64-w64-mingw32-g++)
set(CMAKE_RC_COMPILER x86_64-w64-mingw32-windres)
```

```bash
brew install mingw-w64            # or your distribution's mingw-w64 package
# in the FLTK 1.4 source folder
cmake -B build-win64 -DCMAKE_TOOLCHAIN_FILE=mingw64.cmake -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_INSTALL_PREFIX=$HOME/fltk-win64 \
      -DFLTK_BUILD_TEST=OFF -DFLTK_BUILD_EXAMPLES=OFF -DFLTK_BUILD_FLUID=OFF \
      -DFLTK_BUILD_FLTK_OPTIONS=OFF -DFLTK_BUILD_SHARED_LIBS=OFF -DFLTK_BUILD_GL=OFF \
      -DFLTK_USE_SYSTEM_LIBJPEG=OFF -DFLTK_USE_SYSTEM_LIBPNG=OFF -DFLTK_USE_SYSTEM_ZLIB=OFF
cmake --build build-win64 && cmake --install build-win64
# in the VirtualT folder
make WIN=64 FLTKWIN=$HOME/fltk-win64
```

`FLTKWIN` defaults to `../fltk-win64` (or `../fltk-win32`). The programs
go in `win64` or `win32` and the objects in `obj-win64` or `obj-win32`,
apart from the native build's, so both can be built side by side. The
programs link FLTK and the C/C++ runtime statically and need only DLLs
that come with Windows, including the Universal C Runtime that Windows 10
and 11 have built in.

`make WIN=64 installer` (or `WIN=32`) also builds an installer,
`win64/VirtualT-1.8.5-windows-x64-setup.exe`, with NSIS 3
(`brew install makensis`, or your distribution's `nsis` package; set
`MAKENSIS` if it has another name). The script is
`installer/virtualt.nsi`. It installs for the current user without
administrator rights, into `%LOCALAPPDATA%\Programs\VirtualT`, since
VirtualT keeps its emulation files in the folder it starts in; the Start
menu (and optional desktop) shortcut starts there. It holds the same files
as the .zip plus `doc` (for Help), adds VirtualT to Installed apps, and its
uninstaller asks before deleting the model folders' RAM, ROM and setup
files.

Built on Linux with MinGW-w64 GCC 16.2 and FLTK 1.4.5, and tested under
Wine 11.22: Zork I through z100's test harness with REX 4.8 and REX 4.9,
the socket debugger, the CPU Registers, Disassembler and Memory Editor
windows, and an IDE project built, linked and run. On Windows 10 (built
there with MSYS2's MinGW-w64), both builds passed the same z100 tests,
including the TPDD ones over a com0com virtual serial port pair, model
switching, and the IDE debugger (breakpoints, stepping, watches). Sound
and printing are untested. The
Visual Studio project (`VirtualT.vcproj`, Visual Studio
2008) is also from upstream and is untested.

## Icon and app-menu launcher (Linux)

VirtualT's windows carry the icon on their own. To add VirtualT to the
desktop's app menu:

```bash
install -Dm755 virtualt ~/.local/bin/virtualt
for s in 16 24 32 48 64 128 256; do install -Dm644 icons/virtualt-$s.png ~/.local/share/icons/hicolor/${s}x${s}/apps/virtualt.png; done
install -Dm644 icons/virtualt.svg ~/.local/share/icons/hicolor/scalable/apps/virtualt.svg
install -Dm644 icons/virtualt.desktop ~/.local/share/applications/virtualt.desktop
```

The launcher runs `virtualt` from your `PATH`. Add a
`Path=/home/you/.virtualt` line to the installed `.desktop` file to
choose the folder it starts in. The icons are drawn from
`icons/virtualt.svg`. `icons/mkicon.py` renders the PNGs and regenerates
`src/vticon.cpp` (the window icons) and `icons/virtualt.ico` (the Windows
`.exe` icon) from them.

## License

BSD, as upstream: see [doc/license.html](doc/license.html) and the
header of each source file.

The files this fork adds are under the same BSD license, copyright 2026
Mike Hyde: the source files carry the notice at the top, and it also
covers the icons in [icons/](icons/), which carry no notice. Not covered:
the REX and TS-DOS ROM images in `src/*images.c` (as upstream says of
ROM images) and Ken Pettit's TDock files in [tdock/](tdock/), which stay
under their authors' terms.
