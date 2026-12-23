# Panos commands and command files

What a build or a game needs at the Panos 1.40 prompt, and what goes wrong when a
program is run from a command file.

## Starting Panos

The BBC Micro starts at the MOS's `*` prompt. `*Panos` starts Panos, whose prompt
is `->`. After a plain Break, `*Panos` may answer `No!`, because ADFS has kept
Panos's current directory: type `*DIR` first, or press CTRL-Break for a full
reset.

## The commands

| Command | |
|---|---|
| `cc name` | compile `name-c` to `name-aof` |
| `link a,b,c c,pas` | link the objects with the C and Pascal libraries into `a-rif` |
| `name` or `dfs::0.name` | run `name-rif`, or the command file `name-cmd` |
| `copy from -to to [-force]` | copy files; wildcards such as `dfs::0.*-c` work |
| `copy a,b -to c` | join files: copies `a` and appends `b`, across devices too (below) |
| `copy name-txt` | with no destination, print the file: Panos has no `type` command (CambZ) |
| `create -dir name` | make a directory; not with `-force` (below) |
| `set dir adfs::0.$.chess` | change the current directory |
| `set date 20-dec-86 12:00` | set the clock: Panos accepts only 1910 to 1999 ([files.md](files.md)) |
| `delete dfs::0.*-c -noconfirm` | delete files without asking (below) |
| `show var` | list Panos's global variables, among them the DFS type letters |
| `show var cli$resultcode` | the last command's result: `16_0` is success |
| `set var name "value"` | set a global variable |

**The prompt comes back after a failure as after a success.** A script must look at
`cli$resultcode` after each command. A failed compile leaves `16_8FFFFE00` and a
failed link `16_8FFFFFC0`.

## Command files

A command file has the type `-cmd` and runs when its name is typed, like a
program. Cambridge Chess's `install-cmd`:

```
$ .key Dir[adfs::0.$.chess]
$ . Copy the source of CHESS from the floppy in drive 0 to a hard disc.
$ .    install                         copies it to adfs::0.$.chess
$ .    install -dir adfs::0.$.games    or to another directory
$ create -dir <Dir>
$ copy dfs::0.*-c,dfs::0.*-h,dfs::0.*-dat -to <Dir> -force
$ copy dfs::0.build-cmd,dfs::0.readme-txt -to <Dir> -force
$ set dir <Dir>
$ .echo CHESS source is in <Dir>, now the current directory. Type: build
```

- Every line starts with `$ `. `$ .` starts a comment or a built-in: `.echo`,
  `.key`.
- `.key Dir[default]` declares an argument `-dir`, with a default, used as `<Dir>`.
  Several can be declared: `.key Dir[adfs::0.$.games],Other[dfs::3]` gives `-dir`
  and `-other`, used as `<Dir>` and `<Other>` (CambZ).
- A command file stops at the first command that fails.

### `create -dir` with `-force` deletes the directory first

`create -dir X -force` on a directory that exists tries to delete it and make it
again. An empty directory is replaced without a word. One with files in it is not,
and the command fails, stopping the command file:

```
Error in create : trying to delete existing 'adfs::0.$.games'
Dir not empty, detected by 'BBC'
```

Plain `create -dir X` on a directory that exists says

```
Error in create : trying to create 'adfs::0.$.games'
Already exists
```

but leaves `cli$resultcode` at `16_0`, so the command file goes on. So an
installer should use `create -dir <Dir>` without `-force`, which works whether or
not the directory is there: run a second time, as for an upgrade, or into a
directory that other programs share. (CambZ, on ADFS in Beebium 0.27.1.)

### `delete` asks about each file unless told not to

`delete dfs::1.*-dat -noconfirm` deletes every match without a question, printing
"dfs::1.ee-dat deleted" and so on, in reverse catalogue order. Without the switch
it asks `Delete 'dfs::1.bb-dat'? (Y/N) :` for each file and waits for a whole line:
the line's first character decides, so `yn` and Return deletes. In a script the
lines typed after a bare wildcard `delete` are taken as its answers. `help delete`
lists only `-FILEs`, `-AFTER` and `-BEFORE`; its example shows `-confirm`, and
`-noconfirm` is that switch's usual `-no` form. (CambZ, on DFS.)

### `copy` joins files

Given several sources and one destination, `copy` copies the first and appends the
rest, saying so for each:

```
-> copy p1-dat,p2-dat -to j-dat
p2-dat appended to j-dat
```

The sources may be on different devices. CambZ installs a story too big for one
side of a DFS floppy from the two sides of a double-sided image:

```
copy part1-dat,dfs::3.part2-dat -to adfs::0.$.games.curses-dat -force
```

which made one file of 259,072 bytes from 202,752 and 56,320. (`help copy` gives
the example `Copy kb:first,kb:second -to printer:`.) (CambZ.)

## What goes wrong in a command file

### `fopen` of a disc file fails

A program typed at the Panos prompt opens its files. The same program run from a
command file does not. Panos's tidying up after the failed open frees a field of its
own that it never set (*Beebium*, traced in the coprocessor debugger). Depending on
what that memory holds, `fopen` either returns `NULL` quietly, or Panos prints
"Panic: Store.SystemDeallocate fails" and the machine drops to the BBC Micro's `*`
prompt.

A program that may be started from a command file must do without streams for its
files. Read a file whole with `GetFileInformation` and `LoadFile`, and write one
with `SaveFile`, which replaces any file of that name
([calling-panos-from-c.md](calling-panos-from-c.md)). CambZ reads its story and
saves and restores games that way, so it never has a file open. (CambZ.)

### Standard input is the command file

A program run from a command file has the command file as its standard input. A
game that read its commands with `getchar` met the end of the file and stopped.
Read the keyboard directly, with OSBYTE 129 or `rawkb:`
([keyboard.md](keyboard.md)), whenever the program has the screen. (CambZ.)

### A command file with the name of a file the program loads

After a game run from a command file named like its data file (`dejavu-cmd`,
DFS `e.dejavu`, playing `dejavu-dat`, DFS `d.dejavu`), every later command file
failed with "Channel" from the host's DFS. With another name all was well. Don't
give a command file the leaf name of a file its program loads. (CambZ.)

## Faults in the command interpreter

Found by [drdpj](https://github.com/drdpj) by decompiling Panos 1.40's module
`Command` (39) and calling Acorn's code in Beebium's emulated 32016, with stand-ins
for the rest of the machine; not yet tried at a real prompt. The addresses are
offsets in the 1.40 program image.

- **A file name that is too long, typed to `.obey` or `.run`, hangs Panos.** These
  get the name with `DecodeArg`'s X procedures (`127AD`), into an array with room
  for 124 characters. With a longer name an error is signalled, but at Panos's own
  prompt no program is running that it could be signalled to. Called like that with
  a name of 130 characters, it had not come back after 8 seconds.
- **An error in `<name>` is usually ignored.** The error from substituting a line's
  `<nosuch>` is looked at only for a line of a command file that is being shown
  (`12E3F`). Otherwise the line is obeyed as it is: `.echo <nosuch>` prints
  `<nosuch>`. So whether a mistake stops a command file can depend on `CLI$Echo`.
- **What a command file ended with is never set.** `Command` returns its result but
  doesn't store it where `Program.ObeyFile` and `Program.Execute` were told to, and
  `.obey` and the prompt then check that word (`1284F`, `12F39`), which is whatever
  was on the stack. With the stack filled with `16_80001234`, a command file that ran
  perfectly gave that as its result. After ordinary calls it was usually 0.
- **An alias whose new line is empty runs part of itself.** While looking for
  `.Key`, the rest of the alias is put in the array for the command's name (`12BF8`).
  With `Alias$short` set to `.key X ~`, the command `short a` reports that a program
  wasn't found, the name by then being `X ~`.

Not a fault, but unexpected: `.nonPanosFS` can't be undone except by starting Panos
again, and it also turns off `File`'s check of file names (`049B8`).
([issue 18](https://github.com/rob-smallshire/acorn-32016-notes/issues/18))
