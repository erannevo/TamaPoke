@echo off
rem Windows build of the SDL desktop emulator (Visual Studio 2022+, CMake, Python 3).
rem   tools\emu\win\build.cmd
rem   tools\emu\win\build\Release\tamapoke-emu.exe --scale 2
rem Sprites: run "python tools\unpack_bundle.py" once to fill tools\sdcard\mons.
setlocal
set HERE=%~dp0
set SDL2_VERSION=2.32.10
set DEPS=%HERE%_deps
if not exist "%DEPS%\SDL2-%SDL2_VERSION%\include\SDL.h" (
  echo Downloading SDL2 %SDL2_VERSION% for Visual Studio
  if not exist "%DEPS%" mkdir "%DEPS%"
  curl -sL -o "%DEPS%\SDL2-devel-%SDL2_VERSION%-VC.zip" https://github.com/libsdl-org/SDL/releases/download/release-%SDL2_VERSION%/SDL2-devel-%SDL2_VERSION%-VC.zip || exit /b 1
  tar -xf "%DEPS%\SDL2-devel-%SDL2_VERSION%-VC.zip" -C "%DEPS%" || exit /b 1
)
cmake -S "%HERE%." -B "%HERE%build" -A x64 || exit /b 1
cmake --build "%HERE%build" --config Release || exit /b 1
echo built: %HERE%build\Release\tamapoke-emu.exe
