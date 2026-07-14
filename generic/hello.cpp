/*
 * hello.cpp --
 *
 *	Copyright (c) 2026 Gregor Ebbing
 *
 *	Distributed under the same terms as the Tcl sample extension -- see the
 *	file license.terms in tclconfig/.
 *
 * The C++ template extension TEA asked for in 1999.
 *
 * TEAOverview.html, section "Template Extension", requires:
 *
 *     "A Tcl command implemented in a C++ class using static class
 *      member methods."
 *
 * Here it is. The two things a C++ extension must get right:
 *
 *   1. The Init function is extern "C". Without it the linker exports a
 *      mangled name (_Z9Hello_InitP10Tcl_Interp) and Tcl's load, which looks
 *      for the plain one, does not find it.
 *
 *   2. The command procedure is a *static* member function. A non-static one
 *      carries a hidden this-pointer and has no C-compatible signature; it
 *      cannot be passed to Tcl_CreateObjCommand. The instance travels in the
 *      ClientData instead.
 */

#include <tcl.h>
#include <string>

class Greeter {
public:
    explicit Greeter(std::string greeting) : greeting_(std::move(greeting)) {}

    /* Static: no hidden this-pointer, so it matches Tcl_ObjCmdProc. */
    static int Cmd(ClientData cd, Tcl_Interp *interp,
                   int objc, Tcl_Obj *const objv[])
    {
        if (objc != 2) {
            Tcl_WrongNumArgs(interp, 1, objv, "name");
            return TCL_ERROR;
        }
        /* The instance arrives through ClientData. */
        Greeter *self = static_cast<Greeter *>(cd);
        std::string msg = self->greeting_ + ", " + Tcl_GetString(objv[1]) + "!";
        Tcl_SetObjResult(interp, Tcl_NewStringObj(msg.data(), msg.size()));
        return TCL_OK;
    }

    static void Delete(ClientData cd) {
        delete static_cast<Greeter *>(cd);
    }

private:
    std::string greeting_;
};

/* extern "C": Tcl looks for the unmangled symbol. */
extern "C" DLLEXPORT int
Hello_Init(Tcl_Interp *interp)
{
    if (Tcl_InitStubs(interp, "8.6-", 0) == NULL) {
        return TCL_ERROR;
    }

    Greeter *g = new Greeter("Hallo");
    Tcl_CreateObjCommand(interp, "hello::greet",
                         Greeter::Cmd, g, Greeter::Delete);

    return Tcl_PkgProvide(interp, "hello", "1.0");
}
