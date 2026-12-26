# How cc 1.6 calls functions

**This page is about Acorn's C compiler, cc 1.6.** [PCC for Panos](../pcc/pcc.md)
calls C functions in the same way, so the objects of both can be linked together
(panos-pcc).

This matters to anyone mixing C with assembly language or with another compiler's
code. It isn't a fault, but cc 1.6 doesn't follow Acorn's published standard.

## The caller removes the arguments

The *Panos Technical Reference Manual* (Issue D Provisional, "Return instruction")
says a procedure returns with `RXP N`, where N is the size of the parameters and
results pushed, so the called procedure removes them. **In cc 1.6 the caller removes
them, and every function returns with `RXP 0`.** For `accint(c, s, i, u)`, called
from another C function:

```
        MOVQD   =3, TOS
        MOVQD   =7, TOS
        MOVQD   =-5, TOS
        ADDR    @65, TOS
        CXP     _pccint
        ADJSPB  =-16            ; the caller removes 16 bytes
```

With one or two words of arguments it uses `CMPD TOS, TOS` or `CMPD R0, TOS`
instead of `ADJSPB`, only for their effect on SP. Acorn's C library is compiled the
same way.

This is what lets a function such as `printf` take a varying number of arguments.
It is presumably also why Panos's own procedures must be declared `asm` in C
([../../panos/calling-panos-from-c.md](../../panos/calling-panos-from-c.md)): they follow
the standard and end in `RXP N`. That reason is inferred from the code, and not
stated in a manual that we have found.

## The rest of the convention

From the code cc 1.6 generates:

| | |
|---|---|
| Arguments | Pushed from right to left, so the first is at `12(FP)`. Each takes 4 bytes, or 8 for a floating point number, as a `float` is passed as a `double` |
| Structure arguments | The address is passed, and the *called* function copies the structure to its own frame |
| Structure results | The caller pushes the address of a temporary after the arguments, so it is at `12(FP)` and the first argument at `16(FP)`. The function does **not** return that address in R0 |
| Results | R0, or F0 (with F1) for `float` and `double` |
| Registers | R0 to R7 and F0 to F7 need not be preserved, as in the standard |
| Names | Exported as they are written, with no underscore |

## How it was found

An object from cc 1.6 was disassembled with n32dis, and linked with code from
another compiler that follows the table. Each side called the other with integers,
`float`, `double`, structures of 1, 3, 8, 16 and 48 bytes as arguments and results, a
function pointer, and shared variables. All the results were right on Panos 1.40 in
Beebium. Until the two rows on structures were followed, those calls gave wrong
results. (panos-pcc.)
([issue 29](https://github.com/rob-smallshire/acorn-32016-notes/issues/29))
