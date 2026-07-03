# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# Toolchain auto-detection + build-driver layer (ADDED ALONGSIDE the Makefile).
# ---------------------------------------------------------------------------
# The hand-maintained build stays the source of truth: each config/targets/<t>.mk
# holds the per-target metadata (CROSS, MCPU, sources, linker script). This
# CMake layer does NOT re-express those source lists; it AUTO-DETECTS the
# installed cross-compiler suites on this machine and then drives the existing
# `make TARGET=<t>` flow for the targets whose suite is present, skipping the
# rest gracefully (same policy as scripts/build_core.sh).
#
#   cmake -S . -B build/cmake        # configure: prints the detection report
#   cmake --build build/cmake        # build every detectable representative target
#   cmake --build build/cmake -t bl_report   # just re-print the detection report
#
# Extending it: add MCU names to BL_TARGETS below (or pass -DBL_TARGETS=...),
# each entry is "<target>[:<suite>]"; the suite defaults to the one inferred
# from the target's CROSS prefix. Add a new suite by calling bl_detect_suite().
# See docs/cmake-autodetect.md for the full walk-through.

cmake_minimum_required(VERSION 3.20)

# project(... NONE): we deliberately do NOT let CMake run its own C-compiler
# probe — there is no single compiler here (6 ISAs). CMake is used purely as a
# portable detection + orchestration front-end over the Makefile.
project(bootloader VERSION 0.4 LANGUAGES NONE)

# ---------------------------------------------------------------------------
# Suite detection
# ---------------------------------------------------------------------------
# bl_detect_suite(<KEY> <compiler-exe> [HINTS <dir> ...])
#   Sets, in the parent scope:
#     BL_HAVE_<KEY>   TRUE/FALSE
#     BL_<KEY>_GCC    absolute path to the compiler (when found)
#     BL_<KEY>_CROSS  the CROSS= prefix to hand the Makefile (dir + tool prefix),
#                     empty when the tool is already on PATH (use the .mk default)
# HINTS accept shell globs so versioned install dirs are matched.
# The per-line report is accumulated in a GLOBAL property (list), consumed by the
# bl_report target below.
set_property(GLOBAL PROPERTY BL_DETECT_LOG "")

function(bl_detect_suite KEY EXE)
  cmake_parse_arguments(A "" "" "HINTS" ${ARGN})
  # Expand any globs in the hint list into concrete directories.
  set(_dirs "")
  foreach(h ${A_HINTS})
    file(GLOB _g ${h})
    list(APPEND _dirs ${_g})
  endforeach()

  find_program(BL_${KEY}_GCC ${EXE} PATHS ${_dirs} NO_DEFAULT_PATH)
  if(NOT BL_${KEY}_GCC)
    find_program(BL_${KEY}_GCC ${EXE})   # then fall back to PATH
    set(_onpath TRUE)
  else()
    set(_onpath FALSE)
  endif()

  if(BL_${KEY}_GCC)
    set(BL_HAVE_${KEY} TRUE PARENT_SCOPE)
    # Derive the CROSS prefix "<dir>/<tool>-" from ".../<tool>-gcc".
    get_filename_component(_dir  "${BL_${KEY}_GCC}" DIRECTORY)
    get_filename_component(_name "${BL_${KEY}_GCC}" NAME)
    string(REGEX REPLACE "gcc$" "" _prefix "${_name}")   # "avr-gcc" -> "avr-"
    if(_onpath)
      set(BL_${KEY}_CROSS "" PARENT_SCOPE)               # let the .mk default win
    else()
      set(BL_${KEY}_CROSS "${_dir}/${_prefix}" PARENT_SCOPE)
    endif()
    set_property(GLOBAL APPEND PROPERTY BL_DETECT_LOG "[ok] ${KEY}: ${BL_${KEY}_GCC}")
    message(STATUS "  [ok]   ${KEY}: ${BL_${KEY}_GCC}")
  else()
    set(BL_HAVE_${KEY} FALSE PARENT_SCOPE)
    set_property(GLOBAL APPEND PROPERTY BL_DETECT_LOG "[--] ${KEY}: not found (targets skipped)")
    message(STATUS "  [--]   ${KEY}: not found (targets skipped)")
  endif()
endfunction()

message(STATUS "bootloader: probing installed cross-compiler suites ...")

# GCC-flavoured suites that the Makefile flow (make TARGET=) can drive directly.
bl_detect_suite(arm    arm-none-eabi-gcc)
bl_detect_suite(avr    avr-gcc
  HINTS /home/pierre/avr8-gnu-toolchain-*/*/bin)
bl_detect_suite(riscv  riscv64-unknown-elf-gcc)
bl_detect_suite(avr32  avr32-gcc
  HINTS /home/pierre/avr32/install-*/bin)
bl_detect_suite(xtensa xtensa-esp32-elf-gcc
  HINTS /home/pierre/.espressif/tools/xtensa-esp-elf/*/xtensa-esp-elf/bin)

# Microchip XC suites: detected + reported here, but they have GCC-incompatible
# CLIs and go through scripts/build_xc_*.sh, NOT the make TARGET= flow (see
# toolchains.md). Reported so the layer gives a complete picture.
bl_detect_suite(xc8    xc8-cc      HINTS /opt/microchip/xc8/*/bin)
bl_detect_suite(xc16   xc16-gcc    HINTS /opt/microchip/xc16/*/bin)
bl_detect_suite(xc32   xc32-gcc    HINTS /opt/microchip/xc32/*/bin)
bl_detect_suite(xcdsc  xc-dsc-gcc  HINTS /opt/microchip/xc-dsc/*/bin)

# ---------------------------------------------------------------------------
# Target registration — drive the existing Makefile per target
# ---------------------------------------------------------------------------
# Representative make-sweep targets (all ARM here; extend freely). Each is only
# registered when its detected suite is present. Format: "<target>:<suite>".
if(NOT DEFINED BL_TARGETS)
  set(BL_TARGETS
      "atsamd21g18a:arm"      # Cortex-M0+  (SAMD21, USART)
      "atsame51j20a:arm"      # Cortex-M4F  (SAME5x, USART)
      "atsamc21g18a:arm"      # Cortex-M0+  (SAMC21, CAN-capable)
      "atmega328p:avr"        # AVR 8-bit   (proves multi-suite detection)
  )
endif()

set(BL_APP       "blhex" CACHE STRING "Bootloader personality (APP=) to build")
set(BL_TRANSPORT ""      CACHE STRING "Optional TRANSPORT= override for driven builds")

add_custom_target(bl_all ALL COMMENT "Build all detectable representative targets")

set(_built "")
set(_skipped "")
foreach(entry ${BL_TARGETS})
  string(REPLACE ":" ";" _parts "${entry}")
  list(GET _parts 0 _tgt)
  list(LENGTH _parts _n)
  if(_n GREATER 1)
    list(GET _parts 1 _suite)
  else()
    set(_suite "arm")
  endif()

  if(NOT EXISTS "${CMAKE_SOURCE_DIR}/config/targets/${_tgt}.mk")
    message(WARNING "  target '${_tgt}' has no config/targets/${_tgt}.mk — ignored")
    continue()
  endif()

  if(NOT BL_HAVE_${_suite})
    list(APPEND _skipped "${_tgt}(${_suite})")
    continue()
  endif()

  # Assemble the make invocation, reusing all per-target .mk metadata.
  set(_make_args TARGET=${_tgt} APP=${BL_APP})
  if(BL_TRANSPORT)
    list(APPEND _make_args TRANSPORT=${BL_TRANSPORT})
  endif()
  # For a suite discovered off-PATH (avr32/xtensa/modern-avr) hand the absolute
  # CROSS prefix to the Makefile so it invokes the detected compiler.
  if(BL_${_suite}_CROSS)
    list(APPEND _make_args CROSS=${BL_${_suite}_CROSS})
  endif()

  set(_elf "${CMAKE_SOURCE_DIR}/build/${_tgt}/bootloader_${BL_APP}.elf")
  add_custom_target(bl_${_tgt}
    COMMAND ${CMAKE_COMMAND} -E echo "==> make ${_make_args}"
    COMMAND make -C ${CMAKE_SOURCE_DIR} ${_make_args}
    BYPRODUCTS ${_elf}
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    COMMENT "Building ${_tgt} (${_suite}) via Makefile"
    VERBATIM USES_TERMINAL)
  add_dependencies(bl_all bl_${_tgt})
  list(APPEND _built "${_tgt}(${_suite})")
endforeach()

# A convenience target to re-print the detection report after configure.
get_property(_log GLOBAL PROPERTY BL_DETECT_LOG)
set(_report_cmds "")
add_custom_target(bl_report COMMENT "Toolchain detection report")
add_custom_command(TARGET bl_report POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E echo "Detected cross-compiler suites:")
foreach(line ${_log})
  add_custom_command(TARGET bl_report POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E echo "  ${line}")
endforeach()

message(STATUS "bootloader: registered targets : ${_built}")
if(_skipped)
  message(STATUS "bootloader: skipped (no suite): ${_skipped}")
endif()
