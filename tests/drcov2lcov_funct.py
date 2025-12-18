#!/usr/bin/env python3
"""
Convert a QEMU drcov trace (file.drcov.trace) into LCOV (coverage.info).

- Uses exact instruction starts from `objdump -dl` on the final ELF to map PCs.
- Optionally seeds "lines to cover" (count=0) from .o/.a in baseline dirs,
  so unreferenced functions (dropped by --gc-sections) still appear red.
- Normalizes Windows paths to WSL (/mnt/<drive>/...).

Usage (CLI):
  python3 drcov2lcov.py file.drcov.trace firmware.elf coverage.info \
      /path/to/build_dir_with_o_and_a [...]

Library:
  stats = drcov_to_lcov(trace, elf, out, baseline_dirs=[...])
"""

import os
import re
import sys
import struct
import subprocess
from typing import Dict, List, Tuple, Optional


def _normalize_src_path(p: str) -> str:
    p = p.strip().replace("\\", "/")
    m = re.match(r"^([A-Za-z]):/(.*)$", p)
    if m:
        p = f"/mnt/{m.group(1).lower()}/{m.group(2)}"
    p = os.path.normpath(p)
    if not os.path.isabs(p):
        p = os.path.abspath(p)
    return p


def _run(cmd: List[str]) -> str:
    return subprocess.check_output(cmd, stderr=subprocess.DEVNULL).decode("utf-8", "replace")


def _parse_objdump_lines(objdump_output: str) -> List[Tuple[str, int, int]]:
    """
    Parse `objdump -dl` output and return a list of (addr, file, line) tuples.
    For relocatable objects, addresses are section-relative, but we only need (file,line).
    """
    fl_re   = re.compile(r"^(?P<file>.+?):(?P<line>\d+)(?::\d+)?\s*$")
    insn_re = re.compile(r"^\s*([0-9a-fA-F]+):\s")
    cur_file: Optional[str] = None
    cur_line: Optional[int] = None
    result: List[Tuple[str, int, int]] = []  # (addr, file, line)

    for ln in objdump_output.splitlines():
        mfl = fl_re.match(ln)
        if mfl:
            cur_file = _normalize_src_path(mfl.group("file"))
            cur_line = int(mfl.group("line"))
            continue
        mi = insn_re.match(ln)
        if mi and cur_file is not None and cur_line is not None:
            addr = int(mi.group(1), 16) & ~1
            result.append((addr, cur_file, cur_line))
    return result


def _seed_from_elf_insns(elf_file: str, tool_prefix: str) -> Tuple[Dict[int, Tuple[str, int]], List[int]]:
    """Build insn_map from final ELF: addr -> (file,line), and sorted addr list."""
    objdump = f"{tool_prefix}-objdump"
    dis = _run([objdump, "-dl", "--wide", elf_file])
    triples = _parse_objdump_lines(dis)
    insn_map: Dict[int, Tuple[str, int]] = {}
    for addr, f, ln in triples:
        if addr not in insn_map:
            insn_map[addr] = (f, ln)
    addrs_sorted = sorted(insn_map.keys())
    if not addrs_sorted:
        raise RuntimeError(
            "No instruction addresses found from objdump; "
            "ensure the ELF has DWARF (-g) and objdump -dl shows line banners."
        )
    return insn_map, addrs_sorted


def _seed_from_baseline_dirs(baseline_dirs: List[str], tool_prefix: str) -> Dict[Tuple[str, int], None]:
    """
    Seed zero-count lines from .o and .a found under baseline dirs.
    We parse objdump -dl on each file and collect (file,line), ignoring addresses.
    """
    objdump = f"{tool_prefix}-objdump"
    seen_lines: Dict[Tuple[str, int], None] = {}

    def process_one(path: str):
        try:
            # objdump can read both .o and .a; --wide helps long paths
            txt = _run([objdump, "-dl", "--wide", path])
            for _addr, f, ln in _parse_objdump_lines(txt):
                seen_lines[(f, ln)] = None
        except Exception:
            pass  # ignore files objdump can't handle

    for root in baseline_dirs:
        if os.path.isfile(root):
            if root.endswith((".o", ".a", ".obj", ".lib")):
                process_one(root)
            continue
        for dirpath, _dirs, files in os.walk(root):
            for fn in files:
                if fn.endswith((".o", ".a", ".obj", ".lib")):
                    process_one(os.path.join(dirpath, fn))

    return seen_lines  # set-like keys


def drcov_to_lcov(
    trace_file: str,
    elf_file: str,
    out_file: str,
    tool_prefix: str = "arm-none-eabi",
    quiet: bool = False,
    baseline_dirs: Optional[List[str]] = None,
) -> Dict[str, int]:
    """
    Main converter:
      - Reads drcov BB table
      - Maps executed PCs via final ELF instruction starts
      - Seeds 0-count lines from final ELF (as before)
      - Optionally seeds extra 0-count lines from baseline_dirs (.o/.a),
        so unreferenced code shows up red.

    Returns stats: {'basic_blocks': int, 'unique_lines': int}
    """
    import bisect

    def log(msg: str) -> None:
        if not quiet:
            print(msg)

    # 1) Instruction map from the final ELF
    insn_map, insn_addrs_sorted = _seed_from_elf_insns(elf_file, tool_prefix)

    # 2) Parse drcov BB table (v2 format)
    data = open(trace_file, "rb").read()
    hdr = data.find(b"BB Table:")
    if hdr == -1:
        raise ValueError("BB Table not found in drcov trace")
    bb_count = int(data[hdr:].split(b"\n", 1)[0].decode(errors="replace").split()[2])
    start_off = data.find(b"\n", hdr) + 1
    bb_data = data[start_off:start_off + bb_count * 8]

    bbs: List[Tuple[int, int]] = []
    for i in range(0, len(bb_data), 8):
        chunk = bb_data[i:i + 8]
        if len(chunk) < 8:
            continue
        start_addr, size, _mod = struct.unpack("<IHH", chunk)
        if start_addr and size:
            start_addr &= ~1
            bbs.append((start_addr, start_addr + size))
    log(f"Read {len(bbs)} basic blocks from trace")

    # 3) Baseline: lines from final ELF (0 hits)
    line_hits: Dict[Tuple[str, int], int] = {}
    for addr in insn_addrs_sorted:
        f, ln = insn_map[addr]
        line_hits.setdefault((f, ln), 0)

    # 3b) Optional baseline: add lines from object files / archives
    if baseline_dirs:
        extra = _seed_from_baseline_dirs(baseline_dirs, tool_prefix)
        for key in extra.keys():
            line_hits.setdefault(key, 0)
        if not quiet:
            print(f"Seeded {len(extra)} extra lines from .o/.a in baseline dirs")

    # 4) Mark hits: for each BB, include all ELF instruction starts in [start,end)
    for lo_addr, hi_addr in bbs:
        lo = bisect.bisect_left(insn_addrs_sorted, lo_addr)
        hi = bisect.bisect_left(insn_addrs_sorted, hi_addr)
        for addr in insn_addrs_sorted[lo:hi]:
            f, ln = insn_map[addr]
            line_hits[(f, ln)] = line_hits.get((f, ln), 0) + 1

    log(f"Total unique source lines recorded: {len(line_hits)}")

    # 5) Write LCOV
    with open(out_file, "w") as out:
        current: Optional[str] = None
        for (f, ln) in sorted(line_hits.keys()):
            if f != current:
                if current is not None:
                    out.write("end_of_record\n")
                out.write("TN:\n")
                out.write(f"SF:{_normalize_src_path(f)}\n")
                current = f
            out.write(f"DA:{ln},{line_hits[(f, ln)]}\n")
        if current is not None:
            out.write("end_of_record\n")

    log(f"Wrote LCOV coverage to {out_file}")
    return {"basic_blocks": len(bbs), "unique_lines": len(line_hits)}


# ------------- CLI -------------
#def _main(argv: List[str]) -> int:
#    if len(argv) < 4:
#        print(f"Usage: {argv[0]} <file.drcov.trace> <elf-file> <output.info> [baseline_dir ...]")
#        return 1
#    trace, elf, out = argv[1], argv[2], argv[3]
#    baseline_dirs = argv[4:] if len(argv) > 4 else None
#    try:
#        stats = drcov_to_lcov(trace, elf, out, baseline_dirs=baseline_dirs)
#        print(f"Generated LCOV: {stats}")
#        return 0
#    except Exception as e:
#        print(f"ERROR: {e}")
#        return 2
#
#
#if __name__ == "__main__":
#    sys.exit(_main(sys.argv))
