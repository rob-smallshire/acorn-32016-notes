# Making Panos discs and Econet archives on a modern machine

How [Cambridge Chess](https://github.com/rob-smallshire/cambridge-chess) and [CambZ](https://github.com/rob-smallshire/cambz) make their DFS floppies and the zip archive for an
Econet file server, with oaknut, and what to watch for. The script that does it
for chess is
[`tools/make-discs.sh`](https://github.com/rob-smallshire/cambridge-chess/blob/master/tools/make-discs.sh).
How Panos names files on each filing system is in
[../filing-systems/names.md](../filing-systems/names.md).

## What to ship

| File | For | Contents |
|---|---|---|
| `chess-game.ssd` | playing from a floppy | the program, its data, `readme-txt` |
| `chess-source.ssd` | building | the source, `install-cmd`, `build-cmd`, the data, `readme-txt` |
| `chess.zip` | an Econet file server | both, in a directory `Chess` with `_c`, `_h`, `_cmd`, `_dat`, `_txt`, `_rif` |

Each disc has a short `readme-txt` saying what to type, with the version. Panos has
no `type` command: `copy readme-txt`, with no destination, prints it, so a readme
should fit on the screen together with that command (CambZ).

## oaknut's `disc` command

[oaknut-disc](https://pypi.org/project/oaknut-disc/) reads and writes Acorn DFS,
ADFS and AFS disc images, and zip archives with Acorn file information, on any
modern machine. Pin it in `pyproject.toml` and run it as `uv run --locked disc`.
`disc --help` and `disc COMMAND --help` describe it fully.

```sh
disc create dist/chess-game.ssd --title "CAM CHESS"
disc put --meta-format none dist/chess-game.ssd:r.chess build/panos/chess-rif
disc put --meta-format none dist/chess-game.ssd:t.readme panos/play.txt
```

- A path in an image is `IMAGE:INNER`, the inner path in Acorn form, with `.`
  separating directories. On DFS a Panos file `name-type` is `letter.name`, with the
  type's letter from the table in [../filing-systems/names.md](../filing-systems/names.md): `r.chess`
  for `chess-rif`.
- **`--meta-format none`** stops `disc put` looking for Acorn metadata beside the
  host file (an `.inf` sidecar, extended attributes or a `,fff` name suffix).
  Without it, what happens to lie on the host can change the image.
- **Don't put an empty file on a DFS image.** oaknut puts an empty file at the start
  sector of the next file but lists it above that file in the catalogue. Acorn DFS,
  looking for room for a new file, then sees a gap that is not there: a game saved
  on CambZ's test disc overwrote the commands of the next test. Put a byte in it
  (CambZ's `czech.cmds` is a blank line). (CambZ.)
- Other commands worth knowing: `disc cat` (print a file), `disc get` and `disc
  export` (copy out), `disc find`, `disc compare` (are two images equivalent),
  `disc identify`, and `disc adfs`, `disc dfs` and `disc afs` for each filing
  system's administration, including making hard disc images.

Beebium's console has `put` and `get` for the floppy of a running machine, with
Panos names: `console put src/chess.c --as chess-c`.

## The Econet archive

A BBC Micro with a 32016 and no drives at all can run Panos from an Econet file
server, and play and build from there. `chess.zip` is made for that: one directory
`Chess` to unpack onto the server, holding the program and the source, so there is
no install step.

```sh
disc create dist/chess.zip
for d in Chess Chess._c Chess._h Chess._cmd Chess._dat Chess._txt Chess._rif; do
    disc mkdir dist/chess.zip:$d
    disc set-datestamp dist/chess.zip:$d 1986-12-20T12:00:00
done
disc put --meta-format none --filetype 0xfff --datestamp 1986-12-20T12:00:00 \
    --access WR/R dist/chess.zip:Chess._c.chess src/chess.c
```

- **Names follow the ADFS form**, `Chess._c.chess` for `chess-c`, as Panos expects
  on the network.
- **Each file carries Acorn information** in the zip's "ARC0" extra field, as
  SparkFS writes it: load and exec addresses holding RISC OS filetype `&FFF` (Text,
  which is what Panos gives every file) and the date, and access `WR/R`. A RISC OS
  archiver (SparkFS, SparkPlug) restores them on unpacking; a plain unzip does not.
- **Paths in `disc put` use `.`, not `/`.** With `/`, oaknut made flat members named
  `Chess._c.chess` instead of a directory tree.
- **`--filetype 0xfff`**, not `fff`, which is refused.
- **Date everything in the 1980s**, directories too: Panos shows a 2026 date as
  hexadecimal, and fixed dates make the archive the same, byte for byte, at every
  build.
- Check it with `unzip -l`, which should show `Chess/_c/chess` and so on, and with
  Python's `zipfile` for the extra fields.

On the server, from Panos on the client:

```
-> set dir nfs:$.Chess
-> chess
-> build        (as a user who may write to Chess)
```

The archive was tested on an emulated **Acorn Level 3 File Server** (Beebium preset
`model-b-l3fs-aun`), with a diskless Model B+ and 32016 as station 1, running ANFS
4.18, connected by AUN over the loopback interface. Playing worked even for a user
with only read access, who can save games with `nfs:&.name-dat`. Building worked
with all the temporary files on the server, in 17 minutes at real speed against
under 10 from a hard disc. **Unpacking on a real RISC OS server with SparkFS has not
been tried.**

Setting up a server disc that starts Panos over the network is a project of its own:
it needs Panos's library on the server and a boot file pointing Panos at it
(`A0:$.PanosLib` becomes `nfs:$.PanosLib`). On a real Master with no disc drives,
Panos hung just after its banner, unless `*FADFS` was typed before `*NET` and
`*Panos`, or ADFS was unplugged with `*UNPLUG 13` and CTRL-BREAK: see
[../filing-systems/econet.md](../filing-systems/econet.md#a-master-with-adfs-can-hang-as-panos-starts).
