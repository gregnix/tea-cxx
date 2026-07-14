# all.tcl -- entry point for the test suite.
#
#   make test
#
# or, by hand:
#
#   TCLLIBPATH=. tclsh tests/all.tcl

package require Tcl 8.6-
package require tcltest 2.2

tcltest::configure -testdir [file dirname [file normalize [info script]]]
tcltest::configure {*}$argv

exit [expr {[tcltest::runAllTests] ? 1 : 0}]
