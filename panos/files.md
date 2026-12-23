# Files and filing systems under Panos

How Panos names files on each filing system, what DFS floppies allow, and how
Panos reaches a filing system at all. Making disc images and archives on a modern
machine is in [../guides/discs-and-archives.md](../guides/discs-and-archives.md).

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

## Floppies are DFS

Panos reads Acorn DFS floppies, as `dfs::0` for drive 0. Make them single-sided,
80 tracks, 200 KB (`.ssd`). DFS's limits shape a project:

- **Seven-character names.** Choose names for source and data that fit, and use
  the same names on ADFS and Econet. CambZ renamed `enhanced.c` to `enhance.c`,
  `plus_fns.c` to `plusfns.c` and `property.c` to `prop.c`.
- **31 files a side.**
- **200 KB a side.** Cambridge Chess's source and its 117 KB program do not fit on
  one side together.
- **Don't compile on a floppy**: the compiler's temporary file cannot grow past the
  file stored after it ("program failure ... event 1 8"). Copy the source to a
  hard disc first.
- **A command file must not share its leaf name with a file its program loads**:
  DFS keeps them apart only by the directory letter, and after `e.dejavu` ran a
  program that loaded `d.dejavu`, every later command file failed with "Channel"
  ([commands.md](commands.md)).

## Dates

Panos gives its files the RISC OS filetype `&FFF` and a RISC OS date. Panos 1.40
shows a date in 1986 properly, but one in 2026 as raw hexadecimal. So set the
clock to the 1980s (`set date 20-dec-86 12:00`) before making files, and date the
files of an archive in the 1980s.

**Why: Panos 1.40 accepts only the years 1910 to 1999** (drdpj, from decompiling
Panos). Its time stamp counts hundredths of a second from the start of 1900 in five
bytes, enough for about 348 years, and files on ADFS and DFS keep the whole stamp in
their load and execution addresses, so a 2026 date is stored properly. But the
procedure that decides whether a time is valid (`00C75`, in module `TimeAndDate`)
refuses any year outside 1910 to 1999, and everything goes through it. So in 2026
`BinaryTime` gives `F0606E00`, "Time not set"; `SetBinaryTime` and turning a stamp
into text give `F0606E01`, "Invalid binary time"; and `SYS$Time` and `SYS$Date` are
`<unset>`. The rest of the module assumes the 1900s too:

- the century of a standard time, such as `1985-02-17 11:23:12.14`, is always written
  as `19`, and no other is accepted;
- a two-digit year means 19xx, so `17 Feb 26` is 1926, and 00 to 09 are refused;
- `set date 23-dec-2026 12:34` is understood by `set`, which allows four digits, but
  Panos then refuses it: "Invalid binary time, detected by 'Time'".

**On a Master, Panos starts in 1926.** It takes the year from the Master's clock as
two digits. `show date` looks right, as `23 Dec 26`, but a file made then is stamped
`13D1D1C058`, 23 December 1926 (MOS 3.20's `*TIME` also says 1926). Set the date by
hand before making files. Seen by booting Panos 1.40 in Beebium.

A year with the same calendar as 2026 keeps the days of the week right: 1998, 1987
or 1981, for example.

**Econet dates stop in 1996.** In two places Panos makes a year as 1981 plus four
bits, so it can give only 1981 to 1996: the date of a file on a file server that has
no Panos stamp (`09641`), and the time from the file server, which Panos can use to
set its clock (`13B2E`). Later file servers are believed to keep three more bits of
the year in the top of the day's byte, and Panos doesn't take them out: `13B2E`
passes the whole byte on as the day, so with those bits set the day would be over
31, be refused, and leave the clock unset. That is from reading the code, not tried
with a server.
([issue 10](https://github.com/rob-smallshire/acorn-32016-notes/issues/10))

## Aliases for devices

A device name can be an alias, held in a global string: `Context$fred` with the
value `adfs:$.fred.` makes `fred:report` mean `adfs:$.fred.report`. An alias can
lead to another, up to ten deep, and a circle gives an error
([library-faults.md](library-faults.md), drdpj).

## How Panos reaches a filing system

The 32016 has no disc of its own. Every file operation is an ordinary MOS call made
from the 32016 and run by the Tube host code at `&0400` on the BBC Micro
(*Beebium*, traced):

- Panos selects the host's filing system with OSBYTE 143 (service call 18: 4 for
  DFS, 8 for ADFS) only when an operation names another one, and does not switch
  back.
- It sets the DFS directory with `*DIR`, reads a DFS catalogue raw (OSWORD `&7F`),
  and loads a whole file with one OSFILE.

So a host command run through Panos, such as `Star LOAD`, runs under whichever
filing system loading `Star` itself selected. It works from the hard disc, but
from a floppy it cannot, and `Star DISC` leaves Panos unable to find its own
commands on the hard disc. (CambZ.)
