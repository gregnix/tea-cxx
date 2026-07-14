#!/bin/bash -norc
dnl	configure.ac -- tea-cxx
dnl
dnl	The C++ template extension that TEAOverview.html asked for in 1999.
dnl
dnl	Everything here is ordinary TEA except the two lines marked below.

#--------------------------------------------------------------------
# The package name and version.
#--------------------------------------------------------------------

AC_INIT([hello],[1.0])
AC_CONFIG_AUX_DIR([tclconfig])

#--------------------------------------------------------------------
# Standard TEA setup: find Tcl, load its configuration, set up the C
# compiler. Nothing C++-specific yet.
#--------------------------------------------------------------------

TEA_INIT()

TEA_PATH_TCLCONFIG
TEA_LOAD_TCLCONFIG

dnl To build a Tk extension, uncomment these two and TEA_PUBLIC_TK_HEADERS
dnl below. Then name BOTH --with-tcl and --with-tk when configuring: the
dnl search heuristic can otherwise take Tcl from one installation and Tk from
dnl another, and nothing will tell you until it fails somewhere unrelated.
dnl
dnl TEA_PATH_TKCONFIG
dnl TEA_LOAD_TKCONFIG

TEA_PREFIX
TEA_SETUP_COMPILER

#--------------------------------------------------------------------
# The sources. TEA_ADD_SOURCES needs no changes for C++ -- it strips
# whatever extension it finds when forming the object name, so hello.cpp
# becomes hello.o like any .c would.
#--------------------------------------------------------------------

TEA_ADD_SOURCES([hello.cpp])
TEA_ADD_HEADERS([])
TEA_ADD_INCLUDES([])
TEA_ADD_LIBS([])
TEA_ADD_CFLAGS([])
TEA_ADD_STUB_SOURCES([])
TEA_ADD_TCL_SOURCES([])

#--------------------------------------------------------------------
# Headers, threads, shared/static, the compiler flags.
#--------------------------------------------------------------------

TEA_PUBLIC_TCL_HEADERS
dnl TEA_PUBLIC_TK_HEADERS

TEA_ENABLE_THREADS
TEA_ENABLE_SHARED
TEA_CONFIG_CFLAGS
TEA_ENABLE_SYMBOLS

#--------------------------------------------------------------------
# ---- The two lines this whole repository is about. ----
#
# They must come AFTER TEA_CONFIG_CFLAGS: TEA_SETUP_CXX rewrites the
# SHLIB_LD that macro computed, and reuses its CFLAGS_DEFAULT,
# CFLAGS_WARNING and SHLIB_CFLAGS.
#--------------------------------------------------------------------

TEA_SETUP_CXX
TEA_CXX_RUNTIME

#--------------------------------------------------------------------
# Stubs. Without USE_TCL_STUBS the extension links against libtcl and
# then runs only with the exact Tcl it was built against.
#--------------------------------------------------------------------

AC_DEFINE(USE_TCL_STUBS, 1, [Use Tcl stubs])
dnl AC_DEFINE(USE_TK_STUBS, 1, [Use Tk stubs])

TEA_MAKE_LIB
TEA_PROG_TCLSH

AC_CONFIG_FILES([Makefile pkgIndex.tcl])
AC_OUTPUT
