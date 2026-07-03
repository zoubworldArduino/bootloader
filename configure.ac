# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# GNU autoconf toolchain auto-detection layer for the portable bootloader.
# ------------------------------------------------------------------------
# This is the autoconf EQUIVALENT of the CMake layer in CMakeLists.txt. Like it,
# configure does NOT compile anything itself and does NOT re-express the per-target
# source lists: the hand-written Makefile + config/targets/<t>.mk stay the single
# source of truth. configure only AUTO-DETECTS the installed cross-compiler suites
# and emits config.mk (paths / CROSS overrides) plus a convenience Makefile.detected
# that drives the existing `make TARGET=<t>` flow, skipping absent suites gracefully.
#
#   autoreconf -i        # or: autoconf   -> produces ./configure
#   ./configure          # detect suites, write config.mk + Makefile.detected
#   make -f Makefile.detected                       # build the configured target
#   make -f Makefile.detected TARGET=atmega328p     # build any other target
#
# See docs/autoconf-detect.md for the full walk-through and the CMake mapping.

AC_PREREQ([2.69])
AC_INIT([bootloader], [0.4], [zoubata@yahoo.fr])
AC_CONFIG_MACRO_DIR([m4])
# Self-contained: pull the detection macro in directly so `autoconf` alone works
# even without aclocal having generated aclocal.m4.
m4_include([m4/bl_detect.m4])

# --- user selection (optional) ---------------------------------------------
AC_ARG_WITH([target],
  [AS_HELP_STRING([--with-target=MCU],
     [default target for Makefile.detected (default: atsamd21g18a)])],
  [BL_TARGET=$withval], [BL_TARGET=atsamd21g18a])
AC_ARG_WITH([app],
  [AS_HELP_STRING([--with-app=APP],
     [default bootloader personality APP= (default: blhex)])],
  [BL_APP=$withval], [BL_APP=blhex])
AC_SUBST([BL_TARGET])
AC_SUBST([BL_APP])

# A basic host compiler is handy for the unit-test flow (make test); not fatal.
AC_PROG_CC
AC_PROG_SED

# --- cross-compiler suite detection ----------------------------------------
bl_summary=""
AC_MSG_NOTICE([bootloader: probing installed cross-compiler suites ...])

# GCC-flavoured suites the Makefile flow (make TARGET=) can drive directly.
BL_DETECT_SUITE([arm],    [arm-none-eabi-gcc])
BL_DETECT_SUITE([avr],    [avr-gcc],
  [/home/pierre/avr8-gnu-toolchain-*/*/bin/avr-gcc])
BL_DETECT_SUITE([riscv],  [riscv64-unknown-elf-gcc])
BL_DETECT_SUITE([avr32],  [avr32-gcc],
  [/home/pierre/avr32/install-*/bin/avr32-gcc])
BL_DETECT_SUITE([xtensa], [xtensa-esp32-elf-gcc],
  [/home/pierre/.espressif/tools/xtensa-esp-elf/*/xtensa-esp-elf/bin/xtensa-esp32-elf-gcc])

# Microchip XC suites: detected + reported, but they have GCC-incompatible CLIs
# and build via scripts/build_xc_*.sh, NOT the make TARGET= flow (see toolchains.md).
BL_DETECT_SUITE([xc8],    [xc8-cc],     [/opt/microchip/xc8/*/bin/xc8-cc])
BL_DETECT_SUITE([xc16],   [xc16-gcc],   [/opt/microchip/xc16/*/bin/xc16-gcc])
BL_DETECT_SUITE([xc32],   [xc32-gcc],   [/opt/microchip/xc32/*/bin/xc32-gcc])
BL_DETECT_SUITE([xcdsc],  [xc-dsc-gcc], [/opt/microchip/xc-dsc/*/bin/xc-dsc-gcc])

# --- emit the driven build glue --------------------------------------------
AC_CONFIG_FILES([config.mk Makefile.detected])
AC_OUTPUT

# --- final report (mirrors the CMake bl_report target) ---------------------
echo
echo "Detected cross-compiler suites:"
echo "$bl_summary"
echo
echo "  default target : $BL_TARGET   (APP=$BL_APP)"
echo "  build it with  : make -f Makefile.detected"
echo "  any target     : make -f Makefile.detected TARGET=<mcu>"
echo
