# Pandora

Pandora is the 32016's own ROM. It starts the 32016, finds its memory, gives a
prompt at which `*` commands can be typed, and moves bytes across the Tube for
whatever runs on the 32016, Panos included. The version known on the Cambridge
Workstation's 4 MB board is **2.00**, and it is 32 KB long; it is also the one in
Beebium, and on the real 1 MB Second Processor that ns32k-probe measured. Earlier
versions exist: a real Second Processor has **0.61**, and Beebium has run 0.61 and
**1.00** as well (econet-boot).

Pandora is known to have faults, and they will be recorded here.

## What the notes know of it

- **Its banner gives the memory it found.** The Workstation's manual shows
  `PANDORA 32000 2.00           4096 KB`
  ([../hardware/workstation-board.md](../hardware/workstation-board.md#what-a-program-would-notice),
  *Manual*).
- **Where it is.** On the Workstation's board it appears at `F00000` to `F0FFFF`,
  repeated at `F80000` to `F8FFFF`. The manual gives `F00000` to `F3FFFF`, but the
  circuit diagram selects it only to `F0FFFF`
  ([../hardware/workstation-board.md](../hardware/workstation-board.md#the-memory-map-after-booting)).
  While the board boots, the ROM appears at every address.
- **It never reads the Workstation's configuration links**, S1 to S8 at `F90000`,
  so only software that reads them would notice how they are set
  ([../hardware/workstation-board.md](../hardware/workstation-board.md#what-a-program-would-notice)).
- **Its EPROMs are labelled 2.00.** One photographed on a Workstation board is
  labelled "PANDORA 2.00 H", the high half
  ([../hardware/workstation-board.md](../hardware/workstation-board.md)).
- **Its prompt accepts the host's commands**, such as `*ADFS`, `*MOUNT 0`,
  `*SAVE` and `*LOAD`. Its `*LOAD` and `*SAVE` move a whole file in one transfer
  ([../filing-systems/adfs.md](../filing-systems/adfs.md#the-symptom)).
- **Its Tube transfers have limits of pace.** ns32k-probe measured, on a real 6 MHz
  board, how fast the host may send or take each byte before bytes are lost: 29 to
  30 µs a byte for the transfers of one byte at a time, and 11.5 µs a byte when
  sending 256 bytes to the host. An ordinary ADFS is faster than that in places, and
  loses data ([../filing-systems/adfs-findings.md](../filing-systems/adfs-findings.md#what-was-expected),
  ns32k-probe).
- **Its loop for sending 256 bytes to the host** is at `&F00508` to `&F0051E`. It
  waits for room in Tube register 3 before each byte
  ([../filing-systems/adfs-findings.md](../filing-systems/adfs-findings.md), *Beebium*, traced).
- **Beebium runs the real Pandora 2.00 ROM**, with its timing fitted to
  ns32k-probe's measurements
  ([../filing-systems/adfs-findings.md](../filing-systems/adfs-findings.md#how-it-was-tested)).

- **A fixed 2.00 exists.** drdpj's
  [pandora-adfs-fix](https://github.com/drdpj/pandora-adfs-fix) is Pandora 2.00 with a
  change for ADFS. Its banner says 2.00, like Acorn's; a change to make it `2.00f1` has
  been offered ([its pull request 2](https://github.com/drdpj/pandora-adfs-fix/pull/2)).
  On a real board, probably 10 MHz, the ROM with that banner started, and Panos ran with
  it from an Econet file server in 3 of 3 tries. That doesn't test its
  fix for ADFS, as ADFS was unplugged (econet-boot).

- **It knows nothing of file names.** Its strings name no filing system, and Panos
  takes paths apart itself
  ([../filing-systems/names.md](../filing-systems/names.md#where-a-path-is-taken-apart),
  panos-modula2-fixed). Pandora hasn't been disassembled to be sure.

## Faults

### Panos from Econet stalls with 1.00, in emulation

With Pandora 1.00, Panos stalled in all 6 tries to start it from an Econet file
server in Beebium, where 0.61 and 2.00 reached the prompt. The 32016 had taken an
exception, NMI or ABT, and was stuck reporting it. **Not known** whether the fault is
Pandora's or Beebium's, and 1.00 hasn't been tried on a real machine.
([../filing-systems/econet.md](../filing-systems/econet.md#the-stall-with-pandora-100),
econet-boot.)
