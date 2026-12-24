# Faults in Acorn's Pascal compiler

Faults in Acorn's Pascal compiler for Panos, version 3.5, with its back end
`LLbe`.

## `<=` and `>=` between sets are always true as values

Written, or stored in a boolean, `<=` and `>=` between two sets are always true.
The wrong answers come without a word.

```pascal
program setle(output);
type s = set of 0..3;
var p, q: s; b: boolean;
begin
  p := [0, 2]; q := [2, 3];
  writeln(p <= q);
  b := p >= q; writeln(b);
  if p <= q then writeln('if: true') else writeln('if: false');
  if p >= q then writeln('if: true') else writeln('if: false')
end.
```

It writes:

```
 True
 True
if: false
if: false
```

Neither set is inside the other, so all four should be false. The last two are
right: as the condition of an `if`, the comparison is compiled differently. `=`,
`<>` and `in` were right as values in the programs tried.

**Cause:** the intermediate code from Acorn's front end looks right, as it asks for
a comparison of the two sets that makes a value, and another back end that takes the
same code gives false. So the fault seems to be in `LLbe`, which Acorn's C compiler
shares ([../c/compiler-faults.md](../c/compiler-faults.md)).

**Way round:** use an `if`:

```pascal
if p <= q then b := true else b := false;
```

Found by [drdpj](https://github.com/drdpj), and run on Panos 1.40 in Beebium, with
ADFS. Not yet tried on a real machine.
([issue 25](https://github.com/rob-smallshire/acorn-32016-notes/issues/25))
