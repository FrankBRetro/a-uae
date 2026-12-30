# A-UAE

UAE for the Atari: [WinUAE](https://github.com/reinauer/WinUAE) as a native program for the 68030, for [SpriNTtoMac](https://github.com/FrankBRetro/SpriNTtoMac) and other MiNT systems, with a launcher made with SpIDE.
How to use it is in `README.TXT`.

    sh build.sh        fetches WinUAE and zlib, builds everything into DIST/A-UAE and installs it on SpriNTtoMac's drive (--no-install: only builds; DRIVE=folder: another drive). Needs m68k-atari-mint-g++ with MiNTLib and gemlib, and ../spasm
    make HOST=1        the emulator for this machine without a window, for tests: UAE_FRAMES=500 UAE_PPM=out.ppm ./uae-host -f config

| | |
|---|---|
| `od-mint/` | the part for MiNT and GEM: window, keys, mouse, joystick, Falcon sound, memory, and doing without threads |
| `patches/` | small changes in WinUAE: the 68k as a host, drawing without a thread, sleeping between pictures, graphics card memory without a JIT, no side files on 8.3 drives |
| `launcher/` | `AMIGA.PRG` |
| `configs/` | Workbench 1.3, 2.04, 3.1 and games |

The emulator is the work of Toni Wilen (WinUAE), Bernd Schmidt (UAE) and many others; only the port is ours. It is a
separate project that they did not make or approve: please report problems at
https://github.com/FrankBRetro/a-uae/issues and not to them. The port was written with an AI model, Anthropic's Claude, directed and tested by Francis C Bullen.

GPL version 2 or later. No Kickstart, Workbench or game is in here, and `.gitignore` keeps them out.
