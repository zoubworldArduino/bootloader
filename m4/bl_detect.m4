# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
#
# BL_DETECT_SUITE(KEY, EXE, [GLOB-HINT])
# --------------------------------------
# Autoconf mirror of the CMake bl_detect_suite() function (see CMakeLists.txt).
#
# Probes for one cross-compiler suite named KEY, whose driver executable is EXE
# (e.g. avr-gcc). If GLOB-HINT is given it is a shell glob of candidate absolute
# paths to the executable (versioned vendor install dirs that live OFF $PATH);
# those are tried FIRST so an off-PATH vendor toolchain wins, exactly like the
# CMake layer's NO_DEFAULT_PATH pass. Otherwise (or on miss) $PATH is searched.
#
# Sets and AC_SUBSTs, for the given KEY:
#   BL_HAVE_<KEY>     yes | no
#   BL_<KEY>_GCC      absolute path to the driver (empty when absent)
#   BL_<KEY>_BINDIR   directory of the driver, but ONLY when found off $PATH
#                     (empty when on $PATH -> the config/targets/<t>.mk default
#                     CROSS prefix is used unchanged)
#   BL_<KEY>_CROSS    "<dir>/<prefix>" convenience form (informational)
#
# Every result line is appended to the shell var $bl_summary for the final report.
AC_DEFUN([BL_DETECT_SUITE],
[
  bl_found=
  bl_onpath=no
  m4_ifval([$3],
  [# off-PATH pass: first existing/executable match of the glob hint wins
   for bl_cand in $3; do
     AS_IF([test -x "$bl_cand"], [bl_found=$bl_cand; break])
   done])
  AS_IF([test -z "$bl_found"],
    [AC_PATH_PROG([bl_path_][$1], [$2], [])
     AS_IF([test -n "$bl_path_$1"], [bl_found=$bl_path_$1; bl_onpath=yes])])

  AS_IF([test -n "$bl_found"],
    [BL_HAVE_$1=yes
     BL_$1_GCC=$bl_found
     bl_dir=`AS_DIRNAME(["$bl_found"])`
     bl_name=`AS_BASENAME(["$bl_found"])`
     bl_prefix=`echo "$bl_name" | sed -e 's/gcc$//' -e 's/cc$//'`
     BL_$1_CROSS="$bl_dir/$bl_prefix"
     AS_IF([test x"$bl_onpath" = xyes],
       [BL_$1_BINDIR=""],
       [BL_$1_BINDIR="$bl_dir"])
     bl_summary="$bl_summary
  ok  $1: $bl_found"
     AC_MSG_NOTICE([  ok   $1: $bl_found])],
    [BL_HAVE_$1=no
     BL_$1_GCC=""
     BL_$1_CROSS=""
     BL_$1_BINDIR=""
     bl_summary="$bl_summary
  --  $1: not found (targets skipped)"
     AC_MSG_NOTICE([  --   $1: not found (targets skipped)])])

  AC_SUBST([BL_HAVE_$1])
  AC_SUBST([BL_$1_GCC])
  AC_SUBST([BL_$1_CROSS])
  AC_SUBST([BL_$1_BINDIR])
])
