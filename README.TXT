A-UAE - WinUAE for SpriNT, in a window
=======================================
AMIGA.PRG   the launcher, made with SpIDE
UAE.TTP     the emulator: WinUAE 6.1 as a program for the 68030 with a 68882

You need
  KICK\     Kickstart files (.ROM, 256 or 512 KB, not packed). The names do not matter: AMIGA.PRG
            looks into them. They are Commodore's copyright and are not part of this.
  DISKS\    WB13.ADF, WB204.ADF, WB31.ADF: your Workbench disks. For others see Settings.

Start
  WB13.UAE     Workbench 1.3    an Amiga 500 with 3 MB
  WB204.UAE    Workbench 2.04   an Amiga 500+ with a 68020 and 10 MB
  WB31.UAE     Workbench 3.1    an Amiga 4000 with a 68030 and 10 MB
  GAMES.UAE    games            an Amiga 500 with 1 MB, disk drives at their real speed
Double-click one in AMIGA.PRG, or in the desktop once AMIGA.PRG is installed there for *.UAE and
*.ADF (Options > Install application). An .ADF then starts with GAMES.UAE. If its name has a 1 and
there is the same with a 2 ("Game (Disk 1 of 2)"), that one is in the second drive.

In the window
  Mouse: the Amiga's pointer goes where yours is. In games (absolute_mouse=none) it only gets the movements.  Close box: the Amiga is switched off.
  Games: joystick in port 1, or the arrow keys with Alternate as the button.
  Without Kickstart files the free AROS ROM inside can be used: take the line "; amiga kick=" out.

Hard disks: the line "; amiga drive=" names a folder or an .HDF file.
If it is too slow or the sound breaks up: Settings has Pictures (every 2nd, 3rd or 4th is shown; gfx_framerate) and Sound
(49, 25 or 16 kHz, or none; sound_frequency, sound_output). Demos that work the chips hard may be slower than an Amiga.

Graphics card: a box in Settings (gfxcard_size=16, gfxcard_type=ZorroIII). It needs a 68020 or better and Picasso96 on the
  Amiga's hard disk, with its monitor "uaegfx"; then ScreenMode offers modes of up to 1280 x 1024 with 8 to 32 bits. If the
  Amiga's screen is bigger than the Atari's, it moves with the pointer.
Not yet: CD32 and CDTV, whose drives need threads. cpu_speed=max works, but reads the clock too often.
It takes about 60 MB of fast RAM.

Licence: GNU GPL version 2 or later, see COPYING. WinUAE is by Toni Wilen and many others, its
version for Unix and the Mac by Stefan Reinauer. The MiNT part and the launcher: (c) 2026 Francis C
Bullen. Whoever gets UAE.TTP has a right to its sources: get.sh fetches exactly those that it was
made from, patches/ and od-mint/ are what we changed and added.
