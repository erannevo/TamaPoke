# Desktop emulator on Windows

The SDL emulator in `tools/emu` built with Visual Studio instead of g++. It
compiles the same sources as `build.sh`, unmodified; only the two POSIX headers
`main_sdl.cpp` uses (`unistd.h`, `sys/select.h`) have Windows stand-ins in
`shim/`, with `win_stdin.cpp` reading the console on a thread so typed serial
commands still reach the firmware.

Needs Visual Studio 2022 or newer (C++ workload), CMake 3.21+ and Python 3.

```powershell
python tools\unpack_bundle.py      # once: sprites into tools\sdcard\mons
tools\emu\win\build.cmd            # downloads SDL2 2.32.10 (VC) into _deps the first time
tools\emu\win\build\Release\tamapoke-emu.exe --scale 2
```

All options of the emulator work (`--fast 60`, `--save`, `--wipe`, `--shot`);
see `tools/emu/README.md`. For headless shots set `SDL_VIDEODRIVER=dummy`;
`--lang N` takes the shot in language N (`Lang` order in `i18n.h`: 1 English,
7 Hebrew).
