# Velocity Car Race

A retro-style 3D racing game written in **ISO C99** using **OpenGL 1.0**.
Every texture, 3D model, music track and sound effect is generated
procedurally by the programme itself at runtime — there are no external
asset files.

## Features

- Three race types: **circuit** (1–9 laps), **sprint** and **drag**,
  with 5 embedded tracks each (15 total).
- Three car models (numbered, no trademarks) with different top speed,
  grip and braking characteristics, plus upgradable parts
  (engine / tyres / brakes, 3 levels each).
- Automatic or manual 6-speed transmission (manual: A / Z to shift by
  default, rebindable).
- 33 car colours: black, white, grey and 5 tones of every primary and
  secondary colour.
- In-race HUD: standings, minimap (with the start/finish line marked),
  speedometer and rear-view mirror — each can be toggled before the race
  or during it (F1–F4).
- AI opponents (0–7) — the game can also be played without any computer
  players; pause menu (ESC) with settings, results table.
- Menu system: Play / Settings (graphics, sound, keyboard, language,
  reset to defaults) / About / Exit.
- Procedural soundtrack: a menu theme and two racing themes rendered by a
  built-in software synthesiser (drums, bass, lead, arpeggio, echo), plus
  engine, skid, wind, crash and UI sounds.
- Languages: **English (UK)**, **English (US)** (default), **Turkish**.
- Settings are saved to `velocity-car-race.cfg` in the directory that
  contains the executable.

## Building

Dependencies (Debian/Ubuntu package names):

```
sudo apt install gcc make libgl1-mesa-dev libx11-dev libasound2-dev
sudo apt install gcc-mingw-w64                          # Windows builds
sudo dpkg --add-architecture i386 && sudo apt update    # 32-bit Linux build
sudo apt install gcc-multilib libgl1-mesa-dev:i386 \
                 libx11-dev:i386 libasound2-dev:i386
```

Targets:

```
make linux64  # 64-bit Linux executable (velocity-car-race-linux64)
make linux32  # 32-bit Linux executable (velocity-car-race-linux32)
make win64    # 64-bit Windows executable (velocity-car-race-win64.exe)
make win32    # 32-bit Windows executable (velocity-car-race-win32.exe)
make linux    # linux64 + linux32
make win      # win64 + win32
make          # everything (default, same as "make all")
```

The Windows builds use the MinGW-w64 cross compilers
(`x86_64-w64-mingw32-gcc` / `i686-w64-mingw32-gcc`) by default;
they can be overridden with `make win64 WIN64CC=...` and
`make win32 WIN32CC=...`.

## Default controls

| Key         | Action          |
| ----------- | --------------- |
| Arrow keys  | Drive           |
| Space       | Handbrake       |
| A / Z       | Gear up / down (manual transmission) |
| F1–F4       | Toggle HUD panels |
| ESC         | Pause           |

All driving keys can be rebound in *Settings → Keyboard*.

## Licence

Copyright (c) 2026 Ercan Ersoy. Released under the MIT Licence —
see the [LICENSE](LICENSE) file for details.
