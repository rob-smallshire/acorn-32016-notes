# Faults in Acorn's Modula-2 tools

Faults in the Modula-2 compiler `m2c` and linker `m2l` under Panos 1.40.

## `m2l` links a program and then crashes

The newer `m2l` (3 October 1985, 47,580 bytes) links a program properly, and then
crashes with "Undefined instruction trap". The linked program is good:

```
-> m2l Hello
*** Exception: Undefined instruction trap
*** Detecting facility: 32000
...
Executing at PC: 16_224231, MOD: 16_032C (invalid)
-> Hello
Hello from Modula-2 under Panos
```

The values of PC and MOD can differ each time: they are whatever is near the start
of memory.

**Cause:** its way of ending expects something its beginning doesn't do. `m2l` ends
by returning from its main module, which goes to a procedure of its library meant to
return straight to Panos:

```
ENTER   [], 0
MOVD    20(SB), 0(FP)   ; the frame pointer kept at the start
MOVQD   0, R0
EXIT    []
EXIT    []              ; leave the main module's frame too
RXP     8
```

The second `EXIT` needs the main module to have a frame of its own, but `m2l`'s main
module begins with calls and has no `ENTER`. Panos starts a program with FP = 0, so 0
is what was kept: the second `EXIT` sets SP to 0, and `RXP` returns to whatever is in
the first bytes of memory. A program that ends with `Program.Stop` isn't affected;
the compiler `m2c` has the same library, and does that.

**Way round:** ignore the message, as everything has been written by then. In a
command file, `CLI$Stop` decides whether an error like this stops the rest.

Found by [drdpj](https://github.com/drdpj), with `m2l Hello` on Panos 1.40 in
Beebium, and in an interpreter that showed each instruction up to the crash. Not yet
tried on a real machine.
([issue 22](https://github.com/rob-smallshire/acorn-32016-notes/issues/22))
