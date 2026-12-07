# Windows (MSVC) build of the SDL desktop emulator in tools/emu, the same
# sources build.sh compiles with g++. Their files are used unmodified; only
# unistd.h / sys/select.h get Windows stand-ins (shim/, win_stdin.cpp).
#
#   tools\emu\win\build.cmd
#   tools\emu\win\build\Release\tamapoke-emu.exe --scale 2
cmake_minimum_required(VERSION 3.21)
project(tamapoke_emu_win LANGUAGES CXX)

if(NOT MSVC)
  message(FATAL_ERROR "This is the MSVC build; on macOS/Linux use tools/emu/build.sh")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
get_filename_component(EMU_DIR "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
get_filename_component(ROOT "${EMU_DIR}/../.." ABSOLUTE)
find_package(Python3 REQUIRED COMPONENTS Interpreter)

# SDL2's official Visual Studio package (libsdl-org/SDL releases), unpacked
# into _deps by build.cmd.
set(SDL2_VERSION 2.32.10)
set(SDL2_DIR_VC "${CMAKE_CURRENT_SOURCE_DIR}/_deps/SDL2-${SDL2_VERSION}")
if(NOT EXISTS "${SDL2_DIR_VC}/include/SDL.h")
  message(FATAL_ERROR "SDL2 ${SDL2_VERSION} not found in ${SDL2_DIR_VC}; run build.cmd")
endif()

set(GEN "${CMAKE_BINARY_DIR}/gen")
add_custom_command(
  OUTPUT "${GEN}/sketch.cpp" "${GEN}/proto.h"
  COMMAND "${Python3_EXECUTABLE}" -I -X utf8 "${CMAKE_CURRENT_SOURCE_DIR}/prep.py" "${ROOT}/TamaPoke.ino" "${GEN}"
  DEPENDS "${ROOT}/TamaPoke.ino" "${EMU_DIR}/genproto.py" "${CMAKE_CURRENT_SOURCE_DIR}/prep.py"
  COMMENT "genproto.py + sketch.cpp")

add_executable(tamapoke-emu
  "${GEN}/sketch.cpp"
  "${EMU_DIR}/wavout.cpp"
  "${ROOT}/gbsynth.cpp" "${ROOT}/pet.cpp" "${ROOT}/i18n.cpp" "${ROOT}/party.cpp"
  "${ROOT}/battle.cpp" "${ROOT}/link.cpp" "${ROOT}/save.cpp" "${ROOT}/inventory.cpp"
  "${ROOT}/wild.cpp" "${ROOT}/steps.cpp"
  "${EMU_DIR}/host_impl.cpp" "${EMU_DIR}/font.cpp" "${EMU_DIR}/clock.cpp" "${EMU_DIR}/main_sdl.cpp"
  win_stdin.cpp)
target_include_directories(tamapoke-emu PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}"
  "${CMAKE_CURRENT_SOURCE_DIR}/shim"
  "${GEN}" "${EMU_DIR}" "${ROOT}" "${SDL2_DIR_VC}/include")
target_compile_definitions(tamapoke-emu PRIVATE
  SPRITE_DIR="${ROOT}/tools/sdcard/mons"
  _CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_WARNINGS NOMINMAX _USE_MATH_DEFINES)
# char is unsigned on the ESP32-S3; /W0 matches build.sh's -w
target_compile_options(tamapoke-emu PRIVATE /utf-8 /bigobj /J /EHsc /Zc:__cplusplus /W0 /MP)
target_link_libraries(tamapoke-emu PRIVATE
  "${SDL2_DIR_VC}/lib/x64/SDL2main.lib" "${SDL2_DIR_VC}/lib/x64/SDL2.lib" shell32)
set_target_properties(tamapoke-emu PROPERTIES LINK_FLAGS "/SUBSYSTEM:CONSOLE")
add_custom_command(TARGET tamapoke-emu POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different "${SDL2_DIR_VC}/lib/x64/SDL2.dll" "$<TARGET_FILE_DIR:tamapoke-emu>")
