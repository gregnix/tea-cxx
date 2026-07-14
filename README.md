# tea-cxx — trying to make TEA build C++

**Status: an experiment.** This works, on three platforms, but it has not been
proposed to anyone and it has not yet been used on a real extension. I am about to
put it under two of my own C++ extensions to find out what it actually gets wrong.
Until that has happened, treat it as a sketch that compiles.

If you have a C++ Tcl extension and a spare afternoon, I would like to hear what
breaks.

---

## What it does

TEA has no C++ support. `tclconfig/tcl.m4` contains no `AC_PROG_CXX`, no
`CXXFLAGS`, no `.cpp` — not one occurrence — and `Makefile.in` has a `.c`
inference rule and nothing else. So every C++ extension arranges the same three
things by hand: find a C++ compiler, compile `.cpp`, get the C++ runtime linked.

This is a working C++ extension built with TEA, plus the macros that make it work.

```bash
./configure --with-tcl=/usr/lib/tcl9.0
make
make test
sudo make install
```

```tcl
% package require hello
1.0
% hello::greet Welt
Hallo, Welt!
```

---

## Using it

**`aclocal.m4`:**

```m4
builtin(include,tclconfig/tcl.m4)
builtin(include,tclconfig/tea-cxx.m4)
```

**`configure.ac`** — two lines, *after* `TEA_CONFIG_CFLAGS`, because `TEA_SETUP_CXX`
rewrites the `SHLIB_LD` that macro computed:

```m4
TEA_CONFIG_CFLAGS
TEA_ENABLE_SYMBOLS

TEA_SETUP_CXX          dnl C++ compiler, C++ linker, -std=, -fPIC
TEA_CXX_RUNTIME        dnl static C++ runtime (the default)
```

`TEA_ADD_SOURCES` needs no change — it already accepts `.cpp`, because it strips
whatever extension it finds when forming the object name.

**`Makefile.in`:**

```makefile
CXX		= @CXX@
CXXFLAGS_STD	= @CXXFLAGS_STD@
CXXFLAGS	= @CXXFLAGS@
CXXCOMPILE	= $(CXX) $(DEFS) $(INCLUDES) $(AM_CPPFLAGS) $(CPPFLAGS) \
		  $(AM_CFLAGS) $(CXXFLAGS)

.SUFFIXES: .c .cpp .$(OBJEXT)

.cpp.@OBJEXT@:
	$(CXXCOMPILE) -c `@CYGPATH@ $<` -o $@
```

---

## The macros

### `TEA_SETUP_CXX`

**Finds the compiler** — `AC_PROG_CXX`, `AC_PROG_CXXCPP`.

**Links with the C++ driver.** This is the part that is easy to get wrong.
`tclConfig.sh` reports `TCL_SHLIB_LD` as `${CC} -shared`, and `TEA_CONFIG_CFLAGS`
carries that into `SHLIB_LD`. Link C++ objects with the C driver and the C++
runtime symbols stay undefined:

```
$ gcc -shared -o mylib.so mylib.o -ltclstub8.6      # links fine
$ nm -D mylib.so | grep -c " U _Z"
2                                                    # …and will not load
```

The extension builds, `make` reports success, and it fails at `load` — at the
user's site. So the macro swaps the driver:

```
SHLIB_LD = ${CXX} ${CXXFLAGS} ${LDFLAGS_DEFAULT} -shared
```

Adding `-lstdc++` would also work, but it hardcodes a GNU library name. Swapping
is portable: `g++`, `clang++` and `cl` each know what runtime their own objects
need. On MSVC, `SHLIB_LD` is `link.exe` and carries no `${CC}` — the substitution
then does nothing, which is correct.

**Builds `CXXFLAGS` the way TEA builds `CFLAGS`**, reusing `CFLAGS_DEFAULT`,
`CFLAGS_WARNING` and `SHLIB_CFLAGS` — `-O2`, `-Wall` and `-fPIC` mean the same to
the C++ compiler.

**Sets the C++ standard.** `--with-cxx-standard=17` (default; 11, 14, 17, 20, 23).
Without an explicit `-std=`, the compiler picks its own, and that changes between
compiler versions.

### `TEA_CXX_RUNTIME`

Links the C++ runtime statically. **Default: yes.**

A C++ extension linked against a shared `libstdc++` needs it present on the target
machine, in a compatible version. On Windows that means shipping
`libstdc++-6.dll` and `libgcc_s_seh-1.dll` beside the extension — and a starpack
is then no longer one file.

```
                        size     depends on
-static-libstdc++       156 KB   nothing
shared libstdc++        118 KB   libstdc++.so.6
```

`--disable-static-cxx` turns it off. This concerns the *C++* runtime only; `libc`
stays shared.

### `TEA_ADD_CXXFLAGS`

The counterpart of `TEA_ADD_CFLAGS`.

---

## What `hello.cpp` shows

Sixty lines, and three things a C++ extension must get right.

**The init function is `extern "C"`.** Without it the linker exports a mangled name
and `load` does not find it:

```
$ nm -D libhello1.0.so | grep Hello_Init
0000000000015810 T Hello_Init            # not _Z10Hello_InitP10Tcl_Interp
```

**The command procedure is a *static* member function.** A non-static one carries a
hidden `this` pointer and has no C-compatible signature. The instance travels in
the `ClientData` — which is what `ClientData` is for.

```cpp
class Greeter {
public:
    static int Cmd(ClientData cd, Tcl_Interp *interp,
                   int objc, Tcl_Obj *const objv[])
    {
        Greeter *self = static_cast<Greeter *>(cd);
        ...
    }
    static void Delete(ClientData cd) { delete static_cast<Greeter *>(cd); }
};

Tcl_CreateObjCommand(interp, "hello::greet", Greeter::Cmd, g, Greeter::Delete);
```

**The `load` prefix is named, and capitalised.** Two traps live there.

*Capitalisation.* Tcl 8.6 capitalises a lowercase prefix for you. Tcl 9 does not:

```
load ... hello    ->  8.6: finds Hello_Init    9.0: seeks hello_Init, fails
load ... Hello    ->  both find Hello_Init
```

*Omitting it.* Tcl then derives the prefix from the file name and stops at the
first character that is not a letter:

```
libhello1.0.so    ->  Hello_Init     correct, by luck
libmd5x1.0.so     ->  Md_Init        wrong: it stopped at the 5
```

It works for a purely alphabetic package name and quietly breaks for `md5`,
`sha256`, `base64` — and it breaks at rename time, long after the index was
written.

---

## Two traps found while building this

### `-fPIC`

The first version of these macros forgot `SHLIB_CFLAGS`. A trivial C++ file built
and loaded anyway. The class-based one did not:

```
relocation R_X86_64_PC32 against symbol `_ZN7Greeter6DeleteEPv'
can not be used when making a shared object
```

The compile succeeds; the *link* fails, with a message that never mentions the
missing flag. It stays invisible until the extension grows a class with
out-of-line member functions — and by then nobody suspects the build.

### Stale objects — and this one is not about C++ at all

`./configure` regenerates the `Makefile` but does not touch the `.o` files. So the
ordinary way to serve both Tcl generations from one tree quietly produces a broken
library:

```bash
./configure --with-tcl=/usr/lib/tcl8.6
make                                  # hello.o compiled against Tcl 8.6 headers

./configure --with-tcl=/opt/tcl9/lib
make                                  # make sees hello.o is newer than hello.cpp
                                      # …and only re-links
```

The link succeeds. `make` reports nothing. And then:

```
% load ./libtcl9hello1.0.so Hello
this extension is compiled for Tcl 8.x
```

One line in `Makefile.in` fixes it, and a C extension is bitten identically:

```makefile
$(PKG_OBJECTS): Makefile
```

With it, switching a tree back and forth between 8.6 and 9.0 needs no
`make distclean`.

---

## Verified

| platform | toolchain | Tcl | build | tests |
|---|---|---|---|---|
| Linux x86-64 | gcc 13.3 | 8.6.14 | ✓ | 7/7 |
| Linux x86-64 | gcc 13.3 | 9.0.2 | ✓ | 7/7 |
| Windows x64 | MSYS2 MinGW64, gcc 15.2 | 9.0.4 | ✓ | 7/7 |
| Windows x64 | **MSVC 19.44 (VS 2022), nmake** | 9.0.4 | ✓ | 7/7 |

The Linux and MinGW rows also cover `make check`, `make install`, and
`package require` through the installed `pkgIndex.tcl`.

Both generations install into one directory; `pkgIndex.tcl` picks at load time.
`--disable-static-cxx` and `--with-cxx-standard=20` both take effect.

The last column matters on its own: `make test` loads the library directly and
never reads the installed `pkgIndex.tcl`, so a broken index passes the test suite.
It was checked by hand.

**Not verified:** macOS.

**Not attempted:** a real extension. That is the next thing, and the reason this is
labelled an experiment.

---

## MSVC — the same gap, and two more layers under it

TEA's *other* build system has the same hole, and getting to the bottom of it took
three attempts. Each failure was silent about its own cause.

**Layer 1: the missing inference rule.** `win/rules.vc` has four rules and every one
is `.c`. `cl` compiles `.cpp` as C++ by extension and embeds the runtime directive
in the object file, which `link.exe` honours — so the *command* is identical to the
C one and only the rule is missing:

```makefile
{$(GENERICDIR)}.cpp{$(TMP_DIR)}.obj::
	$(CCPKGCMD) @<<
$<
<<
```

**Layer 2: the rule is not enough.** Further down, `rules.vc` *clears* the suffix
list and rebuilds it with two entries:

```makefile
.SUFFIXES:
.SUFFIXES:.c .rc
```

NMAKE only consults an inference rule when the suffix is in that list. So the rules
were there, the source was there, and nmake still said:

```
fatal error U1073: cannot make ...\hello.obj
```

Not a word about the suffix list. `.cpp` has to go in there too — which is exactly
the same mistake I had already made once, and fixed, on the autoconf side.

**Layer 3: the patched copy is not even read.** `rules-ext.vc` compares the
extension's `rules.vc` against the one installed with Tcl, and keeps the *installed*
one unless the extension's is **strictly newer**:

```makefile
!if ($(TCL_RULES_MAJOR) != $(OUR_RULES_MAJOR)) || \
    ($(TCL_RULES_MINOR) < $(OUR_RULES_MINOR))
_RULESDIR = .
!endif
```

Both were 1.15. Equal is not less, so Tcl's copy won and the `.cpp` rules were never
read — and the error was the same `U1073`, pointing at the same wrong place. Only
the first line of the log tells the truth:

```
*** Using C:\Tcl9-msvc\lib\nmake\rules.vc
```

### And this is where the whole approach falls apart

Bumping `RULES_VERSION_MINOR` is the sanctioned way for an extension to carry newer
support files. But Tcl 9.0.2 ships 1.15 and **Tcl 9.0.4 already ships 1.16**. An
honest number wins today and loses at the next Tcl release, silently. The number
here is therefore **99** — which wins always, and thereby overrides every future
genuine fix in Tcl's own `rules.vc`.

There is no right number. **An extension cannot durably patch a shared file.** It can
only claim to be newer, and be wrong about that sooner or later.

So `win/` here is a test rig, not a solution. It proves the rules work. The rules
belong in `tcltk/sampleextension`, and the nmake change is not three lines but
**four**: three inference rules *and* the `.SUFFIXES` entry, without which the first
three do nothing.

---

## The background

This is not a new idea. It is an old request nobody answered.

**1999.** [TEAOverview.html](https://www.tcl-lang.org/doc/tea/TEAOverview.html),
TEA's founding document, lists among the requirements for the *template extension*:

> - Showing simplicity of adding a set of C **or C++** source file names at the top
>   of Makefile.
> - **A Tcl command implemented in a C++ class using static class member methods.**

The layout in that same section even names the file:
`example2/generic/tclCppExample.cpp`. It was never written.

**2004.** MAK posts a C++ recipe on [the Tcl wiki](https://wiki.tcl-lang.org/page/TEA).
He gets most of the way, hits `SHLIB_LD`, and asks outright:

> Maybe someone more familiar with autoconf and m4 than I […] can take the above
> information, figure out what to do about SHLIB_LD and make C++ extensions
> directly supported by TEA.

He also guessed, correctly, that his own `-lstdc++` workaround was GNU-specific and
should not be codified. Nobody answered him. `TEA_SETUP_CXX` is an attempt at that
answer: don't add a library — swap the driver.

**2005.** GP asks the same on comp.lang.tcl. The suggestion is to pass `CC=g++`.
That advice has stood for twenty years, and it compiles your **C** files as C++:

```c
Box *b = malloc(sizeof(Box));    /* error: invalid conversion from 'void*' to 'Box*' */
int class = 7;                   /* error: expected primary-expression before 'class' */
```

Fine for a pure-C++ extension. Not fine for a mixed one, which most real extensions
are.

**2026.** `tcl.m4` still contains no `AC_PROG_CXX`.

### Two of the three complaints from 1999 have since fixed themselves

The headers are clean. TEAOverview complains that "the Tcl header files are guilty
of using C++ keywords (e.g. `string` if STL is used), sometimes requiring users to
edit these headers". Not any more:

```cpp
#include <string>
#include <vector>
using namespace std;
#include <tcl.h>              // Tcl 9.0.2 — compiles without a single error
```

Name mangling is handled by `extern "C"`. The build support is what is left.

### The three workarounds in the wild

| workaround | who | what it costs |
|---|---|---|
| `CC=g++` | suggested 2005; used by tileqt, tkdnd | compiles your C as C++; `configure` probes the wrong compiler |
| `-lstdc++` in `TEA_ADD_LIBS` | MAK, 2004 | GNU-specific — breaks under clang's libc++ |
| patch `tcl.m4` locally | MAK, 2004 | every extension re-patches, and again at every TEA update |

---

## Using it as a template

1. Rename `hello` throughout: `configure.ac` (`AC_INIT`), `generic/hello.cpp` (the
   file and the `Hello_Init` function), `pkgIndex.tcl.in` (the `load` prefix),
   `tests/basic.test`.
2. Run `autoconf`.
3. Replace `Greeter` with your own code.

For a **Tk** extension, uncomment `TEA_PATH_TKCONFIG`, `TEA_LOAD_TKCONFIG` and
`TEA_PUBLIC_TK_HEADERS` in `configure.ac`. And then name **both** `--with-tcl` and
`--with-tk` when configuring: the search heuristic can otherwise take Tcl from one
installation and Tk from another, and nothing tells you until it fails somewhere
unrelated.

## Layout

```
configure.ac        AC_INIT, TEA_ADD_SOURCES, and the two C++ lines
configure           generated by autoconf — checked in, as TEA expects
aclocal.m4          includes tcl.m4 and tea-cxx.m4
Makefile.in         the .cpp rule, and $(PKG_OBJECTS): Makefile
pkgIndex.tcl.in     picks the right library for the running Tcl
tclconfig/
  tcl.m4            unchanged, from tcltk/tclconfig
  tea-cxx.m4        the macros
generic/
  hello.cpp         the class-based example
tests/
  all.tcl
  basic.test
win/
  makefile.vc       nmake build
  rules.vc          PATCHED copy -- adds the .cpp inference rules
  rules-ext.vc, targets.vc, nmakehlp.c    unchanged
```

## Licence

The same terms as Tcl, Tk and tclconfig — deliberately. If any of this ever goes
upstream, a different licence would be one more thing for a maintainer to weigh
before looking at the code.

Copyright (c) 2026 Gregor Ebbing. `tclconfig/tcl.m4` (Ajuba Solutions, ActiveState)
and `tclconfig/install-sh` (X Consortium, MIT) are redistributed unchanged and keep
their own notices. See [LICENSE](LICENSE) and `tclconfig/license.terms`.
