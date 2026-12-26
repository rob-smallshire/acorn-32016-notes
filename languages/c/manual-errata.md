# Errata for the 32000 C Reference Manual

Where Acorn's *32000 C Reference Manual* (Issue 1, July 1985) and Acorn's C, cc 1.6,
with its library disagree. None of it is about [PCC for Panos](../pcc/pcc.md). The small programs that tested them are in
[`probes/manual/`](../../probes/manual/).

| Section | The manual | What happens |
|---|---|---|
| 2.1 | `-aof name` names the object file | It has no effect: the file is named after the source |
| 2.1 | `-error name` sends errors to a file | It has no effect: they go to the screen |
| 2.1 | `-help` is an option | It prints only the version |
| 4.4, `assert` | `#include <assert-h>` | The file is on the disc as `ASSER-h`. Use `<asser.h>` |
| 4.4, `longjmp` | `#include <setjmp-h>` | The file is on the disc as `SETJM-h`. Use `<setjm.h>` |
| 4.4, `log` | `<errno-h>` defines `EDOM` | There is no such file |
| 4.3.2 | The mathematical functions listed do not include `tan` or `pow` | Both are there, and worked for the one value tried |
| 3.2.3 | Structures can be assigned and passed as arguments | They can also be returned by a function |

The two header names were cut short by the DFS's limit of seven characters.

The manual is silent on every fault in [compiler-faults.md](compiler-faults.md),
on the sign of `char` and on `>>` of a negative number.

These of its statements were checked, and are right: `enum` is not allowed
(3.3.1), `sizeof` is not allowed in an array's dimension (3.1.3), `+ =` with a
space is an error (3.1.2), structure arguments are passed by value (3.2.3),
`getenv` reads Panos's global variables, and `scanf` accepts `%hd`.
