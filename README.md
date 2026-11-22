# MAX QUALITY

Highest detail, no pop-in, more effects.

Co-op: both players need it (it is part of the CO-OP CODE).

## Video options

Three switches set the game's own video options each time it starts, in
`C:\ProgramData\Ubisoft\Conviction\ConvictionUserPC.ini` (every profile):

- **ALL SETTINGS MAX**: every option at its highest (Shadow Quality one step above High, 16x anisotropic,
  8x anti-aliasing if the GPU has it, unlimited draw distance, ...). VSync is never changed.
- **NATIVE RESOLUTION**: the main monitor's native resolution.
- **MAX REFRESH RATE**: the highest refresh rate the main monitor has at that resolution (exclusive
  fullscreen only; borderless follows the desktop).

Changes made in the game's Options menu are replaced at the next start while a switch is on. The file
only exists after the game's first run, so on a new PC they apply from the second start.

## Install

In [SCC Mod Manager](https://github.com/sccmods/modmanager), press **+** and pick **MAX QUALITY**.

## Notes

- [lead3d-renderer](https://github.com/sccmods/notes/blob/main/lead3d-renderer.md)
- [textures](https://github.com/sccmods/notes/blob/main/textures.md)
- [current-ini-edits](https://github.com/sccmods/notes/blob/main/current-ini-edits.md)
- [video-options-and-config](https://github.com/sccmods/notes/blob/main/video-options-and-config.md)

## Build

Clone [sccmods/modmanager](https://github.com/sccmods/modmanager), run `clone.bat` (puts this repo in
`mods\MaxQuality\`), then `build.bat MaxQuality`. `tests\build.bat` runs the [Video] test. Needs Visual Studio 2022+ with the x86 C++ tools.
