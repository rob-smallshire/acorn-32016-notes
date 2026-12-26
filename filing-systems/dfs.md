# DFS floppies under Panos

What Acorn's DFS allows, and how its limits shape a project. How a Panos type becomes
a DFS directory letter is in [names.md](names.md#the-dfs-letter-for-each-type).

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
  ([../panos/commands.md](../panos/commands.md)).

