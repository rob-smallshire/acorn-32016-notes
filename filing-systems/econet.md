# Starting Panos from an Econet file server

A BBC Micro with a 32016 can start Panos from an Econet file server, with no local
drives: [../guides/discs-and-archives.md](../guides/discs-and-archives.md#the-econet-archive)
says how the files are laid out, and it has worked in Beebium with Acorn's Level 3
file server. These notes are from trying it with a modern file server,
PiEconetBridge, on a Master 128 with ANFS 4.26, in emulation and on a real machine.
How far it gets depends on the version of Pandora. (econet-boot.)

## In emulation

Beebium, as built on 2026-12-31 (commit `861beef2`, not checked against the binary):
a Master 128 with ANFS 4.26 and `--tube-32016` (6 MHz, 1 MB), reaching PiEconetBridge
2.1 over AUN. Panos 1.40 was the one in the preset `model-b-plus-32016-copro`, with its
files made `WR/R` and the `A0:` names in `!Panos` changed to `nfs:`. It was started
with `*Panos`.

**The file server had to be changed** to send data in packets of 1280 bytes instead
of 4096. Unchanged, Panos didn't load in this set-up: "No reply" while loading
`PanosData`.

| Pandora | Result |
|---|---|
| 2.00 | reached the `->` prompt, 3 of 3 |
| 0.61 | reached the `->` prompt, 3 of 3 |
| 1.00 | **stalled while loading, 6 of 6** |

Panos 1.4f1, a third party's modified Panos, behaved like 1.40 with the two that
worked. ANFS was not changed for any of these.

### The stall with Pandora 1.00

It stopped at a different place each time: once after asking for `!Config` (128
bytes, one packet), and otherwise during `PanosData`, after 1, 3, 4, 8 and 9 dots.
Two of the stalls were examined:

- **The 32016 had taken an exception and couldn't report it.** Its Tube register 1
  to the host was full (24 bytes) with the start of a message: `*** Exception (NMI) `
  in one run, `*** Exception (ABT) ` in the other, after a return and line feeds. The
  32016 was stopped at `PC=F001EE`, `PSR=0000`, `R1=F014C1`, `R2=23`, `MOD=C0`,
  `SB=0FFD1E`, unchanged between samples. Register 3, host to parasite, held 2 unread
  bytes.
- **The host was waiting for register 4 to empty**, looping at `&0462` to `&0467` in
  its Tube code with interrupts off. Register 4 held `&26`. The return address on the
  stack, `&8610`, is in ANFS's `tx_calc_transfer`, called from `port_match_found`:
  ANFS was claiming the Tube, from its NMI handler, for the next packet to arrive.
- From ANFS's receive pointers in zero page, the stalls came part-way through a
  block of 10240 bytes, about 2560 and 6400 bytes in. That is a reading of the
  pointers, not a trace.

**Not known:** whether this is a fault of Pandora 1.00 or of Beebium. That 1.00
mishandles an NMI during a Tube transfer from the network is a guess: its NMI code
wasn't disassembled, and the first wrong step wasn't found. Pandora 1.00 hasn't been
tried on a real machine.

## On a real machine: unresolved

A Master 128 with ANFS 4.26 and an external 32016 Second Processor with **Pandora
0.61**, on a real Econet. The board is probably **10 MHz**, not 6: it has an
NS32016D-10, an NS32081D-10, an NS32201D-10 and a 20 MHz crystal, though its clock
hasn't been measured ([../hardware/second-processor.md](../hardware/second-processor.md#its-clock)).
Panos 1.40 and 1.4f1 failed in the same ways. In 16 tries with PiEconetBridge:

- **12 stalled while loading, each time on the last data packet of a block.** The
  file server reported the station as not listening. That the server missed the
  final acknowledgement is suspected, not shown.
- **4 printed Panos's banner and then stalled**, each time after the reply to
  OSGBPB 6 (the current directory).

Tried since, on 2026-12-31:

- **The stall after the banner isn't the file server's.** It happened every time
  with Acorn's Level 3 File Server 1.26 too, run in Beebium and reaching the real
  Econet through a Piconet, after the same OSGBPB 6 reply, which the Master
  acknowledged.
- **Nor is it ANFS's copy loop.** It was the same with ANFS 4.26 in a OneROM, with
  4.26 changed so that its copy loop takes 34.5 µs a byte, and with 4.25 in an
  ordinary ROM.
- **While stalled, the Master didn't answer Econet's requests for its machine
  type**: none of 21, in one stall. At BASIC's prompt it answered all 21.
- **With the Level 3 server, every load into the 32016 worked**, with the sends
  paced. So the stall while loading looks like PiEconetBridge's, though that is an
  inference.
- **Emulation still doesn't do it.** With the 32016 at 10 MHz, ANFS 4.25 and Panos
  1.40, Beebium reached `->` with Pandora 0.61 (2 of 2), 2.00 (1 of 1), and drdpj's
  [pandora-adfs-fix](https://github.com/drdpj/pandora-adfs-fix) (1 of 1).

No cause has been found. These don't look like the stall with Pandora 1.00 in
emulation, and nothing says they are the same fault.

The other real board, ns32k-probe's, loads its programs over Econet without fault,
but it differs in more than one way: it is a 6 MHz board, it has Pandora 2.00, and
its file server runs on RISC OS, not PiEconetBridge. So comparing the two doesn't
single out the clock, Pandora or the server.

## ANFS's copy loop

[adfs-findings.md](adfs-findings.md#what-is-still-open) asked when ANFS's copy loop is
used, as it is faster than Pandora's 29 µs a byte on paper. In ANFS 4.26 it is at
`&A32A`, with its delay, `LDY #6`, at `&A331`: by its cycles, 24.5 µs a byte, in Tube
transfer 1. The same `LDY #6` is in 4.08.53, 4.18, 4.21 (one variant), 4.24, 4.25 and
4.26, read from the [acornaeology](https://github.com/acornaeology/acorn-nfs)
disassemblies.

By the disassembly, it returns the results of OSGBPB 5 and 6: the disc's title and
boot option, and the current directory. Files themselves come through an NMI handler,
paced by the network. So the loop moves only a few bytes, which fits ns32k-probe's
real board having loaded many programs from Econet without a fault.

With Pandora 0.61, emulated Panos still reached `->` with the loop changed to 17 µs
and to 12 µs a byte, once each, and to 34.5 µs. Whether any bytes were lost wasn't
checked, so this shows only that Panos started.
