# File names under Panos

How Panos names files on each filing system, the DFS letter for each type, aliases
for devices, and how Panos reaches a filing system at all. What DFS floppies allow is
in [dfs.md](dfs.md), and making disc images and archives on a modern machine in
[../guides/discs-and-archives.md](../guides/discs-and-archives.md).

## File names

A Panos file name is `name-type`: `chess-c`, `chess-h`, `build-cmd`, `chess-rif`.
The type is not an extension: each filing system stores it differently.

| Filing system | Panos path | Stored as | Limits |
|---|---|---|---|
| DFS floppy | `dfs::0.chess-c` | the file `chess` in DFS directory `c`: `c.chess` | `name` at most 7 characters; the type is one letter (see below); 31 files a side |
| ADFS hard disc | `adfs::0.$.chess.chess-c` | `chess` in a directory `_c`: `$.chess._c.chess` | 10 characters a name |
| Econet (NFS) | `nfs:$.Chess.chess-c` | as ADFS: `$.Chess._c.chess` | as the server allows |

Names in a path are separated by `.`. A filing system is named first: `dfs::0.`,
`adfs::0.$.`, `nfs:$.`. On Econet `&` is the user's own directory:
`nfs:&.mygame-dat`. A name may hold `-`, `$`, `&`, `@` and `_` as well as letters
and digits (CambZ).

## The DFS letter for each type

On DFS the directory is a single character, chosen for each type by a table that
Panos's start-up command file `!Panos` sets as global variables: `File$dfs:-cmd`
is `e.-`, and so on. `show var` lists them, and Acorn's *Panos Guide to Operations*
gives the whole table. The types that matter for C:

| Type | DFS | |
|---|---|---|
| `-c` | `c.` | C source |
| `-h` | `h.` | C header |
| `-aof` | `o.` | object file |
| `-rif` | `r.` | program |
| `-cmd` | `e.` | command file |
| `-dat` | `d.` | data |
| `-lis` | `y.` | listing |
| `-txt` | `t.` | text |
| `-tmp` | `z.` | the compiler's temporary files |

So `chess-c` is `c.chess`, `build-cmd` is `e.build` and `chess-rif` is `r.chess`.
The letter is not always the type's first.

**A type not in the table cannot be stored on a DFS floppy** under a name Panos will
find. On ADFS and NFS, `File$-` maps any type `-xyz` to a directory `_xyz`, so a new
type needs nothing there. On DFS it needs a letter of its own:
`set var file$dfs:-pic "k.-"` would give `-pic` the letter `k`, one of those the
*Guide to Operations* (Table 2-5) leaves to users. A program that must work from a
floppy without such a setting should use the types in the table. (CambZ.)

Panos makes the `_type` directories it needs on ADFS and Econet, such as `_aof`
and `_tmp` when compiling, so a hard disc or an archive need only hold those of
the files it ships.

## Aliases for devices

A device name can be an alias, held in a global string: `Context$fred` with the
value `adfs:$.fred.` makes `fred:report` mean `adfs:$.fred.report`. An alias can
lead to another, up to ten deep, and a circle gives an error
([../panos/library-faults.md](../panos/library-faults.md), drdpj).

## The filing systems Panos knows

Only four, by their numbers in the MOS: DFS (4), NFS (5), ADFS (8) and WDFS (11). If
any other is active when Panos starts, it stops with "unknown filing system is
active" (read, `SetUp` in `HostFiles`). A program can add a device of its own with
`AddDevice`, but must supply the whole driver. (panos-modula2-fixed.)

- **WDFS** is taken to be Acorn's Winchester Disc Filing System, the forerunner of
  ADFS: [BeebWiki's list](https://beebwiki.mdfs.net/Filing_system_numbers) gives 11 as
  "Acorn WDFS", saying it "appears to be"; Acorn's *Winchester Disc Filing System User
  Guide* is dated July 1984; and Panos treats it as ADFS nearly everywhere. No Acorn
  document giving the number has been found. `ReadADFS` has ADFS's number, 8, written into it, so a catalogue of
  `wdfs:` would read ADFS for its contents (read, not run).
- **MMFS** should appear as `dfs:`, as it uses number 4 unless built otherwise, and
  copies the OSWORD `&7F` reads and writes that Panos uses for DFS catalogues. Built
  without `_DFS_EMUL` it is `&74`, which Panos would refuse. Read from MMFS's source;
  never run with Panos.

## Where a path is taken apart

All in Panos, not in Pandora, whose strings name no filing system (Pandora wasn't
disassembled). `SplitName` in `IOSupport` splits `device:path` and follows
`Context$` aliases. `HostFiles` does the rest: `ReplaceExtension` turns `name-ext`
into `_ext.name`, or uses `File$dfs:-ext` on DFS; `MakePath` handles `$`, `&`, `@`,
`^` and `:drive`; and `GoToDirectory` and `SelectDirectory` issue `*DIR`, `*BACK`,
`*SDISC` and `*CDIR` (read). In `dfs::0.x` the device is `dfs` and the path `:0.x`,
which is why an Econet name has one colon: `nfs:$.x`. (panos-modula2-fixed.)

## How Panos reaches a filing system

The 32016 has no disc of its own. Every file operation is an ordinary MOS call made
from the 32016 and run by the Tube host code at `&0400` on the BBC Micro
(*Beebium*, traced):

- Panos selects the host's filing system with OSBYTE 143 (service call 18: 4 for
  DFS, 8 for ADFS) only when an operation names another one, and does not switch
  back. As it starts, though, it selects each of the four in turn, to see which are
  there: with ADFS that can read the disc, and hang a Master with no drives
  ([econet.md](econet.md#why-selecting-adfs-reads-the-disc), panos-modula2-fixed).
- It sets the DFS directory with `*DIR`, reads a DFS catalogue raw (OSWORD `&7F`),
  and loads a whole file with one OSFILE.

So a host command run through Panos, such as `Star LOAD`, runs under whichever
filing system loading `Star` itself selected. It works from the hard disc, but
from a floppy it cannot, and `Star DISC` leaves Panos unable to find its own
commands on the hard disc. (CambZ.)
