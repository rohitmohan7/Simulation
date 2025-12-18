#!/usr/bin/env python3
import struct, subprocess, sys, os, re

if len(sys.argv) != 4:
    print(f"Usage: {sys.argv[0]} <file.drcov.trace> <elf-file> <output.info>")
    sys.exit(1)

trace_file, elf_file, out_file = sys.argv[1], sys.argv[2], sys.argv[3]

# ---------- helpers ----------
def run_cmd(cmd):
    return subprocess.check_output(cmd, stderr=subprocess.DEVNULL).decode(errors="replace")

def get_code_sections(elf):
    """Return list of (name, vma, size) for sections that contain CODE."""
    txt = run_cmd(["arm-none-eabi-objdump", "-h", elf])
    lines = txt.splitlines()
    secs = []
    i = 0
    hdr_re = re.compile(r"^\s*\d+\s+(\S+)\s+([0-9A-Fa-f]+)\s+([0-9A-Fa-f]+)\s+([0-9A-Fa-f]+)\s+")
    while i < len(lines):
        m = hdr_re.match(lines[i])
        if m and i + 1 < len(lines):
            name = m.group(1)
            size = int(m.group(2), 16)
            vma  = int(m.group(3), 16)
            flags = lines[i+1]
            if "CODE" in flags and size > 0:
                secs.append((name, vma, size))
            i += 2
        else:
            i += 1
    return secs

discrim_re = re.compile(r"\s*\(discriminator\s+\d+\)\s*$")
addr2line_cache = {}

def map_pc(pc):
    """Return (file, line) for pc or None."""
    if pc in addr2line_cache:
        return addr2line_cache[pc]
    try:
        out = run_cmd(["arm-none-eabi-addr2line", "-e", elf_file, "-f", "-C", hex(pc)]).strip().splitlines()
        if len(out) < 2:
            addr2line_cache[pc] = None
            return None
        fileline = discrim_re.sub("", out[1].strip())
        if fileline in ("??:0", "??:?"):
            addr2line_cache[pc] = None
            return None
        parts = fileline.rsplit(":", 2)  # tolerate :col
        if len(parts) == 2:
            file, line_str = parts
        else:
            file, line_str, _col = parts
        line = int(line_str)
        file = os.path.abspath(file)
        if not os.path.exists(file):
            addr2line_cache[pc] = None
            return None
        addr2line_cache[pc] = (file, line)
        return addr2line_cache[pc]
    except Exception:
        addr2line_cache[pc] = None
        return None

# ---------- parse drcov ----------
with open(trace_file, "rb") as f:
    data = f.read()
hdr = data.find(b"BB Table:")
if hdr == -1:
    print("ERROR: BB Table not found in drcov trace")
    sys.exit(1)

line = data[hdr:].split(b"\n", 1)[0].decode(errors="replace")
bb_count = int(line.split()[2])

start = data.find(b"\n", hdr) + 1
bb_data = data[start:start + bb_count * 8]

bbs = []
for i in range(0, len(bb_data), 8):
    chunk = bb_data[i:i+8]
    if len(chunk) < 8:
        continue
    start_addr, size, mod_id = struct.unpack("<IHH", chunk)
    if start_addr != 0 and size > 0:
        bbs.append((start_addr, size))
print(f"Read {len(bbs)} basic blocks from trace")

# ---------- baseline: all executable lines ----------
line_hits = {}   # {(file,line): count}
code_secs = get_code_sections(elf_file)
# Thumb instructions are 2 bytes minimum; step by 2 for speed
for _, vma, size in code_secs:
    end = vma + size
    pc = vma
    while pc < end:
        ml = map_pc(pc)
        if ml:
            line_hits.setdefault(ml, 0)
        pc += 2

# ---------- mark executed lines by walking each BB range ----------
for start_pc, size in bbs:
    end = start_pc + size
    pc = start_pc
    while pc < end:
        ml = map_pc(pc)
        if ml:
            line_hits[ml] = line_hits.get(ml, 0) + 1
        pc += 2

print(f"Total unique source lines recorded: {len(line_hits)}")

# ---------- write LCOV ----------
with open(out_file, "w") as out:
    current = None
    for (file, line) in sorted(line_hits.keys()):
        if file != current:
            if current is not None:
                out.write("end_of_record\n")
            out.write("TN:\n")
            out.write(f"SF:{file}\n")
            current = file
        out.write(f"DA:{line},{line_hits[(file,line)]}\n")
    if current is not None:
        out.write("end_of_record\n")

print(f"Wrote LCOV coverage to {out_file}")
