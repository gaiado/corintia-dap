# Escribe build_info.h con de que codigo sale esta compilacion. Se ejecuta en cada
# compilacion (no solo al configurar) y solo toca el archivo si algo cambio.
function(git_short dir out)
  execute_process(COMMAND git -C "${dir}" rev-parse --short HEAD
                  OUTPUT_VARIABLE hash OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
  execute_process(COMMAND git -C "${dir}" status --porcelain --untracked-files=no
                  OUTPUT_VARIABLE dirty OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
  if(NOT hash)
    set(hash "?")
  elseif(dirty)
    set(hash "${hash}+")
  endif()
  set(${out} "${hash}" PARENT_SCOPE)
endfunction()

git_short("${ROOT}" build)
git_short("${ROOT}/NeoDial" engine_build)
execute_process(COMMAND git -C "${ROOT}" log -1 --format=%cd --date=format:%Y-%m-%d
                OUTPUT_VARIABLE date OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
set(engine_version "?")
file(STRINGS "${ROOT}/NeoDial/CMakeLists.txt" line REGEX "set\\(ECHO_FIRMWARE_VERSION")
if(line MATCHES "\"([0-9.]+)\"")
  set(engine_version "${CMAKE_MATCH_1}")
endif()

set(text "#pragma once\n\
#define CORINTIA_BUILD \"${build}\"\n\
#define CORINTIA_BUILD_DATE \"${date}\"\n\
#define CORINTIA_ENGINE_VERSION \"${engine_version}\"\n\
#define CORINTIA_ENGINE_BUILD \"${engine_build}\"\n")
set(old "")
if(EXISTS "${OUT}")
  file(READ "${OUT}" old)
endif()
if(NOT old STREQUAL text)
  file(WRITE "${OUT}" "${text}")
endif()
