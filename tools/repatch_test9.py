#!/usr/bin/env python3
"""Repatch the exact test9 JP 1.0 ROM using newly built kz source artifacts.

The supplied test9 ROM is already patched, so the normal builder rejects its
CRC. This script preserves the original loader backup when rerunning the
package's own filesystem/ROM patcher on that ROM.
"""
import argparse
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile

VERSION = "kz-lite-NZSJ10"
LUA = """\
local args = { ... }
dofile('lua/kz.lua')
local rom = gru.n64rom_load(args[1])
roms[rom:crc32()] = assert(roms[0x0D33E1DB])
local rebuilt = kz_patch(rom, 'lite')
rebuilt:save(args[2])
"""


def payload_offset(rom):
    # The test9 loader uses lui/ori t1 with 0x10000000 | payload address.
    hi, lo = struct.unpack_from(">II", rom, 0x1010)
    if hi & 0xFFFF0000 != 0x3C090000 or lo & 0xFFFF0000 != 0x35290000:
        raise ValueError("ROM does not have the expected test9 loader")
    return (((hi & 0xFFFF) << 16) | (lo & 0xFFFF)) & 0x0FFFFFFF


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path, help="already patched test9 JP 1.0 ROM")
    parser.add_argument("package", type=Path, help="extracted kz-savestates-v4-test9 folder")
    parser.add_argument("output", type=Path, help="new ROM path")
    parser.add_argument("--from-build", type=Path,
                        help="kz source checkout with compiled trainer artifacts")
    args = parser.parse_args()
    source_rom = args.rom.resolve()
    output = args.output.resolve()
    if source_rom == output:
        parser.error("output must differ from input ROM")
    package = args.package.resolve()
    old = source_rom.read_bytes()
    old_payload = payload_offset(old)
    old_kz = (package / "data" / VERSION / "kz.bin").read_bytes()
    old_ovl = (package / "data" / VERSION / "kz-ovl.bin").read_bytes()
    if old[old_payload + 0x60:old_payload + 0x60 + len(old_kz)] != old_kz:
        raise ValueError("input ROM does not contain this test9 kz.bin")
    old_ovl_at = old_payload + 0x60 + (len(old_kz) + 15 & ~15)
    if old[old_ovl_at:old_ovl_at + len(old_ovl)] != old_ovl:
        raise ValueError("input ROM does not contain this test9 overlay")
    output.parent.mkdir(parents=True, exist_ok=True)

    with tempfile.TemporaryDirectory(prefix="kz-repatch-", dir=output.parent) as temporary:
        work = Path(temporary)
        shutil.copytree(package, work / "package", dirs_exist_ok=True)
        work /= "package"
        if args.from_build:
            checkout = args.from_build.resolve()
            for name in ("kz.bin", "kz-ovl.bin"):
                shutil.copy2(checkout / "bin" / VERSION / name,
                             work / "data" / VERSION / name)
            for name in ("hooks.gsc", "ups_size_patch.gsc"):
                shutil.copy2(checkout / "patch" / "gsc" / VERSION / name,
                             work / "data" / VERSION / name)
        (work / "lua" / "repatch-existing.lua").write_text(LUA)
        intermediate = work / "rebuilt.z64"
        subprocess.run([str(work / "bin" / "gru"), "lua/repatch-existing.lua",
                        str(source_rom), str(intermediate)], cwd=work, check=True)
        rebuilt = bytearray(intermediate.read_bytes())
        new_payload = payload_offset(rebuilt)
        new_kz = (work / "data" / VERSION / "kz.bin").read_bytes()
        if rebuilt[new_payload + 0x60:new_payload + 0x60 + len(new_kz)] != new_kz:
            raise ValueError("repatch did not insert the expected kz.bin")
        # kz.lua backs up the current 0x1000 loader, but a patched input ROM
        # already has that loader. Preserve the original game's backup instead.
        rebuilt[new_payload:new_payload + 0x60] = old[old_payload:old_payload + 0x60]
        output.write_bytes(rebuilt)
        print(f"Wrote {output} ({len(rebuilt)} bytes)")


if __name__ == "__main__":
    main()
