# VirtualT

VirtualT emulates the Tandy TRS-80 Model 100, Tandy 102, Tandy 200,
NEC PC-8201A, PC-8300, Kyotronic KC-85 and Olivetti M10 laptops, with an IDE, assembler,
debugger, peripheral emulation and a socket interface for remote control.
It was written by Ken Pettit; version 1.7 (2015) is the last upstream
release. The full manual is in [doc/](doc/) and the change history in
[release.txt](release.txt).

This fork keeps VirtualT building and running on current Linux and adds
REX# support.

## Changes in this fork

- **Builds on current Linux** (GCC 16, FLTK 1.4): fixes for build errors
  and for bugs the newer compiler warns about. A cleanup pass fixed
  `new[]`/`delete` mismatches, variables read before being set, unchecked
  `fread` results, unterminated `strncpy` copies and misleading
  indentation across the source.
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

## Building on Linux

Install a C/C++ compiler, make, and the development packages for FLTK
1.4 (which provides `fltk-config`), libjpeg, libpng, X11, Xft, Xinerama
and fontconfig. Then run:

```bash
make
```

This builds `virtualt` and `vt_client` in the top folder. VirtualT uses
the folder it is started from for its ROMs, RAM and flash files, so run
it from a folder of its own, such as `~/.virtualt`.

## Building on macOS

Install Xcode (or its command line tools) and FLTK, then run `make`:

```bash
brew install fltk
make
```

This builds `virtualt` and `vt_client` in the top folder, as on Linux.
Tested with Apple clang 17 and FLTK 1.4.5 on macOS 15.

The Windows (Visual Studio) build files are from upstream and have not been
tested in this fork.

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
`src/vticon.cpp` from them.

## License

BSD, as upstream: see [doc/license.html](doc/license.html) and the
header of each source file.
