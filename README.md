# Notes on the Acorn 32016 Second Processor

Notes on the software of Acorn's 32016 Second Processor for the BBC Micro, and
of the Acorn Cambridge Workstation: the Panos operating system, the Acorn C
compiler, and in time the other compilers and programs. They record the faults,
shortcomings and quirks found while porting programs to Panos, with a way round
each, so that the next porter need not find them again.

Each finding says what it was measured on. Most were measured on Panos 1.40
and Acorn C 1.6 in the Beebium emulator, and a finding seen on real hardware
says so.

## Sources

The notes began with two ports:

- [Cambridge Chess](https://github.com/rob-smallshire/cambridge-chess), John
  Stanback's 1987 chess program;
- CambZ, a Z-machine for Panos.

## Licence

The writing is under [CC BY 4.0](LICENSE-CC-BY-4.0.txt) and the code under the
MIT License: see [LICENSE](LICENSE).
