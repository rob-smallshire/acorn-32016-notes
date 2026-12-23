"""Does ADFS lose data over the Tube to a 32016? Runs the experiments of ../panos/adfs-findings.md on Beebium.
From the ns32k-probe project.

    python tools/adfs-tube.py saveload HOST MEDIUM [--load-only] [--size BYTES]
    python tools/adfs-tube.py adfstst HOST MEDIUM PROGRAM [--seconds N]

HOST is one of:
    bplus130   a Model B+ with ADFS 1.30 in bank 11 and the 1770 DFS 2.26 in bank 14
    bplus140   the same with ADFS 1.40
    m320       a Master 128 with MOS 3.20, so ADFS 1.50
    m350       a Master 128 with MOS 3.50, so ADFS 2.03
    m320u140   m320, with ADFS 1.40 loaded by *SRLOAD into bank 4 and the Master's ADFS unplugged
    m350u140   m350, the same
MEDIUM is hd (a new 10 MB SCSI disc, ADFS drive 0) or fd (a new 640 KB ADFS floppy).

saveload types *ADFS, *MOUNT 0, *SAVE and *LOAD at Pandora's prompt, with a random file of SIZE bytes (16,439 by
default: 64 sectors and 55 bytes), and counts the wrong bytes in what was saved (read from the image afterwards) and
what was loaded (read from the 32016's memory). --load-only puts the file on the disc beforehand and only loads it.

adfstst runs ns32k-probe's ADFSTST (PROGRAM: the binary, with its .inf beside it) from a DFS disc in floppy drive 0,
logging back to that disc, and prints the log. With fd, the ADFS floppy is in drive 1, and there is no hard disc.

Needs the beebium and oaknut packages (Beebium's Python client has both) and panasm, run by uv, for adfstst. The
server is BEEBIUM_SERVER, by default ~/Code/beebium/build/src/server/beebium-server, and the ROMs are those in
BEEBIUM_ROMS, by default ~/Code/beebium/roms. The images are made in a new temporary directory.
"""
import argparse
import os
import random
import subprocess
import sys
import tempfile
from pathlib import Path

from beebium.client import Beebium
from beebium.client.screen import read_mode7_screen, screen_contains
from oaknut.adfs import ADFS, ADFS_L
from oaknut.dfs import DFS

SERVER = os.environ.get("BEEBIUM_SERVER", str(Path.home() / "Code/beebium/build/src/server/beebium-server"))
ROMS = Path(os.environ.get("BEEBIUM_ROMS", Path.home() / "Code/beebium/roms"))
SAVE_ADDRESS, LOAD_ADDRESS = 0x20000, 0x60000


def _bplus(adfs_filename):
    return ("model-b-plus", ["--fdc", "acorn-1770", "--sideways", f"slot=14:type=rom:image={ROMS / 'acorn-dfs_2_26.rom'}",
                             "--sideways", f"slot=11:type=rom:image={ROMS / adfs_filename}"])


HOSTS = {
    "bplus130": _bplus("acorn-adfs_1_30.rom"),
    "bplus140": _bplus("acorn-adfs_1_40.rom"),
    "m320": ("master-128", []),
    "m350": ("master-128", ["--preset", "master-128-mos-3-50"]),
    "m320u140": ("master-128", []),
    "m350u140": ("master-128", ["--preset", "master-128-mos-3-50"]),
}


def screen(bbc):
    return [line.rstrip() for line in read_mode7_screen(bbc)]


def last_line(bbc):
    lines = [line.strip() for line in screen(bbc) if line.strip()]
    return lines[-1] if lines else ""


def command(bbc, text, seconds=30.0):
    """Types a command at Pandora's prompt; True if the prompt came back within `seconds` of emulated time."""
    bbc.keyboard.type(text + "\n")

    def finished():
        lines = [line.strip() for line in screen(bbc) if line.strip()]
        return len(lines) > 1 and lines[-1] == "*" and lines[-2] == "*" + text

    return bbc.run_until_or_timeout(finished, emulated_seconds=seconds)


def wait(bbc, seconds):
    bbc.run_until_or_timeout(lambda: False, emulated_seconds=seconds)


def with_both_stopped(bbc, copro, action):
    bbc.debugger.ensure_stopped()
    copro.debugger.ensure_stopped()
    result = action()
    bbc.debugger.run(run_counterpart=True)
    return result


def wrong(got, expected):
    return [i for i in range(min(len(got), len(expected))) if got[i] != expected[i]]


def describe(what, got, expected):
    bad = wrong(got, expected)
    where = f", first at {bad[0]}, last at {bad[-1]}" if bad else ""
    print(f"{what}: {len(got)} bytes, {len(bad)} wrong{where}")


def new_disc(work_dirpath, medium, contents=None):
    """A new ADFS image, with `contents` as $.BIG if given, and the server arguments that attach it."""
    if medium == "hd":
        image_filepath = work_dirpath / "scsi0.dat"
        with ADFS.create_file(image_filepath, capacity="10MB", title="T") as adfs:
            if contents is not None:
                adfs.path("$.BIG").write_bytes(contents, load_address=0, exec_address=0)
        return image_filepath, ["--acorn-scsi", "--scsi-hdd", f"0:{image_filepath}"]
    image_filepath = work_dirpath / "floppy.adl"
    with ADFS.create_file(image_filepath, ADFS_L, title="T") as adfs:
        if contents is not None:
            adfs.path("$.BIG").write_bytes(contents, load_address=0, exec_address=0)
    return image_filepath, None


def launch(variant, args):
    bbc = Beebium.launch(server=SERVER, variant=variant, extra_args=args + ["--tube-32016"], startup_timeout=20.0,
                         extra_env={"BEEBIUM_NO_PACING": "1"})
    return bbc


def boot(bbc):
    if not bbc.run_until_or_timeout(lambda: screen_contains(bbc, "Pandora 32000 V2.00"), emulated_seconds=30.0):
        sys.exit("Pandora's banner did not appear:\n" + "\n".join(screen(bbc)))
    wait(bbc, 1.0)


def report_hang(bbc, copro):
    print("\n".join(line for line in screen(bbc) if line.strip()))
    with_both_stopped(bbc, copro, lambda: (print("host:", bbc.cpu.registers), print("32016:", copro.cpu.registers)))


def saveload(host, medium, load_only, size):
    variant, args = HOSTS[host]
    contents = random.Random(1).randbytes(size)
    with tempfile.TemporaryDirectory() as work:
        image_filepath, disc_args = new_disc(Path(work), medium, contents if load_only else None)
        args = args + (disc_args or ["--floppy", f"0:{image_filepath}"])
        with launch(variant, args) as bbc:
            boot(bbc)
            copro = bbc.connect_coprocessor()
            ram = copro.memory.region("ram")
            print("*ADFS:", command(bbc, "ADFS"), " *MOUNT 0:", command(bbc, "MOUNT 0"))
            with_both_stopped(bbc, copro, lambda: (ram.bus.write(SAVE_ADDRESS, contents),
                                                   ram.bus.write(LOAD_ADDRESS, bytes(len(contents)))))
            seconds = 30.0 + size / 1000
            if not load_only:
                saved = command(bbc, f"SAVE BIG {SAVE_ADDRESS:X} +{len(contents):X}", seconds)
                print("*SAVE finished:", saved)
                if not saved:
                    report_hang(bbc, copro)
                    return
            loaded = command(bbc, f"LOAD BIG {LOAD_ADDRESS:X}", seconds)
            print("*LOAD finished:", loaded)
            if not loaded:
                report_hang(bbc, copro)
            got = with_both_stopped(bbc, copro, lambda: bytes(ram.peek.read(LOAD_ADDRESS, len(contents))))
        with ADFS.from_file(image_filepath, read_only=True) as adfs:
            describe("on the disc", adfs.path("$.BIG").read_bytes(), contents)
        describe("loaded", got, contents)


def adfstst(host, medium, program_filepath, seconds):
    variant, args = HOSTS[host]
    with tempfile.TemporaryDirectory() as work:
        work_dirpath = Path(work)
        ssd_filepath = work_dirpath / "program.ssd"
        subprocess.run(["uv", "run", "--project", str(Path.home() / "Code/panasm"), "panasm", "disc", "--new",
                        str(ssd_filepath), str(program_filepath)], check=True, capture_output=True)
        if host.endswith("u140"):
            with DFS.from_file(ssd_filepath) as dfs:
                (dfs.root / "ADFS140").write_bytes((ROMS / "acorn-adfs_1_40.rom").read_bytes(),
                                                   load_address=0x8000, exec_address=0x8000)
        image_filepath, disc_args = new_disc(work_dirpath, medium)
        args = args + ["--floppy", f"0:{ssd_filepath}"] + (disc_args or ["--floppy", f"1:{image_filepath}"])
        drive = 0 if medium == "hd" else 1
        with launch(variant, args) as bbc:
            boot(bbc)
            if host.endswith("u140"):
                command(bbc, "DISC")
                print("*SRLOAD finished:", command(bbc, "SRLOAD ADFS140 8000 4 Q", 30.0))
                command(bbc, "UNPLUG 13")
                bbc.debugger.ensure_running()
                bbc.keyboard.ctrl_break()
                wait(bbc, 3.0)
                bbc.keyboard.type("ROMS\n")
                wait(bbc, 1.0)
                print("\n".join(line for line in screen(bbc) if " 4 " in line or " D " in line))
            command(bbc, "DISC")
            bbc.keyboard.type(f"ADFSTST {drive} DISC\n")
            done = bbc.run_until_or_timeout(
                lambda: any("Finished." in line or "Error" in line for line in screen(bbc)), emulated_seconds=seconds)
            wait(bbc, 3.0)
            print("Finished:" if done else "Did not finish. The screen:")
            if not done:
                print("\n".join(line for line in screen(bbc) if line.strip()))
        with DFS.from_file(ssd_filepath) as dfs:
            try:
                print(dfs.path("$.ADFSLOG").read_bytes().decode("latin-1"))
            except Exception as error:
                print("No log:", error)


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    sub = parser.add_subparsers(dest="what", required=True)
    s = sub.add_parser("saveload")
    s.add_argument("host", choices=HOSTS)
    s.add_argument("medium", choices=("hd", "fd"))
    s.add_argument("--load-only", action="store_true")
    s.add_argument("--size", type=lambda text: int(text, 0), default=0x4037)
    a = sub.add_parser("adfstst")
    a.add_argument("host", choices=HOSTS)
    a.add_argument("medium", choices=("hd", "fd"))
    a.add_argument("program", type=Path)
    a.add_argument("--seconds", type=float, default=300.0)
    arguments = parser.parse_args()
    if arguments.what == "saveload":
        saveload(arguments.host, arguments.medium, arguments.load_only, arguments.size)
    else:
        adfstst(arguments.host, arguments.medium, arguments.program.resolve(), arguments.seconds)


if __name__ == "__main__":
    main()
