# Changelog

## 0.1.0

First cut. Works on Linux and Windows/MinGW; not yet used on a real extension.

- `TEA_SETUP_CXX` — finds a C++ compiler, links with the C++ driver instead of the
  C one, builds `CXXFLAGS` the way TEA builds `CFLAGS` (including `-fPIC`), and
  sets `-std=` explicitly.
- `TEA_CXX_RUNTIME` — links the C++ runtime statically by default;
  `--disable-static-cxx` turns it off.
- `TEA_ADD_CXXFLAGS` — the counterpart of `TEA_ADD_CFLAGS`.
- `generic/hello.cpp` — a Tcl command implemented as a static member function of a
  C++ class, with the instance in the `ClientData`.
- `Makefile.in` — the `.cpp` inference rule, and `$(PKG_OBJECTS): Makefile`. The
  latter has nothing to do with C++: without it, reconfiguring a tree from Tcl 8.6
  to Tcl 9 re-links stale objects, and the extension fails at load with "this
  extension is compiled for Tcl 8.x".
- Builds, tests and installs against Tcl 8.6 and Tcl 9.0 on Linux and
  Windows/MinGW; both libraries live in one directory and `pkgIndex.tcl` picks at
  load time.
- Licensed under the same terms as Tcl/tclconfig.
