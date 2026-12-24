# Faults in Acorn's Modula-2 tools

Faults in the Modula-2 compiler `m2c` and linker `m2l` under Panos 1.40.

## `m2c` stops with "Assertion failed" on a correct module

The compiler of October 1985 ("Modula-2 compiler 181 1.01/21", 210,012 bytes)
sometimes stops on a module that is right:

```
Warning from adfs::0.$.M2.New.m2c: Compiler Error: Assertion failed
Modula-2 exception - HALT
Backtrace:
 Offset 000006C5 in module 'M2Host'
 Offset 00000037 in module 'P4Error'
 Offset 00000132 in module 'P4Error'
 Offset 000000EB in module 'VarAnalyse'
 Offset 000002FC in module 'VarAnalyse'
```

It depends on what was compiled before in the same session. By itself, or after a
restart, the same module nearly always compiles. It was seen on Panos 1.40 in
Beebium, in a command file that compiles 47 modules one after another.

**Cause:** the part that finds out which variables a procedure uses (`1C0D9`) takes
for granted that `ADR` is used on a plain variable. For `ADR (x [i])` it reads a
field that was never set for such an expression, so it finds whatever was in memory.
If that looks like `NIL`, the compiler's own check stops it. For parameters, a few
lines further on, it does check first that it has a variable. Adding that check
cured it: the 47 modules then gave the same object files as before, and the whole
command file ran.

**Way round:** compile the module again by itself, or change the order of the
modules.

## `m2c` can write wrong code in two ways

Found by reading the same compiler's code and what it writes, and comparing that
with Panos 1.40. No program has yet been seen to go wrong because of them.

- **A static link can be left out of a call.** If a procedure inside another passes
  on a `VAR` parameter of the outer one to a procedure beside it, the address of the
  outer procedure's frame has to go on the stack too. If it is in a register already,
  the compiler takes it as done and writes nothing (`50C1`), and the procedure called
  has one word too few. Panos 1.40, which was compiled with a later version, has the
  missing instruction.
- **An index can overwrite the address of its array.** To get the address of an
  element into a given register, the compiler loads the address of the array there,
  and then works out the index without marking that register as in use (`7BC4`). So
  the index can be put in the same register.

`tools/newer_compiler.py` in drdpj's [panos-modula2](https://github.com/drdpj/panos-modula2)
makes a copy of the compiler with all three of these put right. The addresses are
of the code in the compiler's program image.

Found by [drdpj](https://github.com/drdpj) while rebuilding the source of Panos 1.40
with `m2c`.
([issue 28](https://github.com/rob-smallshire/acorn-32016-notes/issues/28))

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
