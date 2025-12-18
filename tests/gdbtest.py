import subprocess
from pathlib import Path

binary_path = "/mnt/c/Users/rohit/Documents/circuit-simulator/src/backend/tests/config/epromcpyAtoB_cfg.bin"

script = Path("gdb_commands.gdb")
script.write_text(f"""
target extended-remote | stdbuf -i0 -o0 -e0 socat - 'UNIX-CONNECT:/tmp/qemu-gdb-socket'
restore {binary_path} binary 0x00049000
quit
""")

# Run gdb-multiarch with the script
subprocess.run(["gdb-multiarch", "-x", str(script)])
