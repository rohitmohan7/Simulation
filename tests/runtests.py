import subprocess
import shutil
import os
from config import epromcpyAtoB
import socket
import time
from drcov2lcov_funct import drcov_to_lcov
import threading
import select

import sys
from pathlib import Path

import subprocess
import sys

try:
    subprocess.run(["make", "debug"], cwd="../../flight", check=True)
except subprocess.CalledProcessError as e:
    print(f"make debug failed (exit {e.returncode})")
    sys.exit(e.returncode)

# only runs if make succeeded
print("make flight succeeded, continuing...")

try:
    subprocess.run(["make", "debug"], cwd="../../maintenance", check=True)
except subprocess.CalledProcessError as e:
    print(f"make debug failed (exit {e.returncode})")
    sys.exit(e.returncode)
    
print("make maintenance succeeded, continuing...")

try:
    subprocess.run(["python3", "PMMBinCombine.py"], cwd="../", check=True)
except subprocess.CalledProcessError as e:
    print(f"combine bin failed (exit {e.returncode})")
    sys.exit(e.returncode)
    
print("Combined PMM binaries, continuing...")
    
#try:
#    subprocess.run(["make", "linux"], cwd="../circuitsimulator/src/backend", check=True)
#except subprocess.CalledProcessError as e:
#    print(f"make linux failed (exit {e.returncode})")
#    sys.exit(e.returncode)

try:
    subprocess.run(["make", "linux_app"], cwd="../circuitsimulator/src/backend", check=True)
except subprocess.CalledProcessError as e:
    print(f"make linux failed (exit {e.returncode})")
    sys.exit(e.returncode)
    
print("make backend succeeded, continuing...")

def uart_reader(sock, f, bufsize=4096, decode=True, errors="ignore"):
    """
    Blocking reader: call sock.recv(bufsize) repeatedly until EOF or socket closed.
    - Does NOT close sock or f.
    - If another thread closes the socket, recv() may raise EBADF (Errno 9) which we treat as exit.
    - If peer closes the socket recv() returns b'' and we exit cleanly.
    """
    try:
        while True:
            try:
                data = sock.recv(bufsize)   # blocking
            except OSError as e:
                # If main thread closed the socket, recv can raise EBADF (Errno 9).
                if getattr(e, "errno", None) == errno.EBADF:
                    break
                # re-raise unexpected socket errors
                raise
            if not data:
                # peer closed connection (clean EOF)
                break

            if decode:
                try:
                    f.write(data.decode(errors=errors))
                except Exception:
                    # fallback if decode unexpectedly fails
                    f.write(repr(data))
            else:
                f.write(data)
            f.flush()
    except Exception:
        # print traceback for debugging but don't try to close sock/f here
        traceback.print_exc()

#remove prev coverage
# Check if folder exists
folder_path = "./out"
if os.path.exists(folder_path) and os.path.isdir(folder_path):
    shutil.rmtree(folder_path)
    #print(f"Folder '{folder_path}' and its contents have been removed.")
#else:
#    print(f"Folder '{folder_path}' does not exist.")

#qemu_bin = "/home/rohit/mk22fqemu/build/qemu-system-arm"
qemu_bin = "../mk22fqemu/build/qemu-system-arm"
#firmware = "/home/rohit/SDK_25_03_00_FRDM-K22F/boards/frdmk22f/driver_examples/i2c/interrupt_b2b_transfer/master/armgcc/debug/i2c_interrupt_b2b_transfer_master.elf"
firmware = "../pmmcombined.bin"
app_elf = "../../flight/debug/flight1.elf"
qemu_dir = os.path.dirname(qemu_bin)
plugin_path = qemu_dir + "/contrib/plugins/libdrcov.so"

uart0 = ["-serial", "null"]
#uart1 = ["-serial", "unix:/tmp/uart1,server,nowait"]
uart1 = ["-serial", "null"]
uart2 = ["-serial", "null"]
uart3 = ["-serial", "unix:/tmp/uart3,server,nowait"]
#uart4 = ["-serial", "null"]
uart4 = ["-serial", "unix:/tmp/uart4,server,nowait"]
uart5 = ["-serial", "null"]

i2c0 = ["-serial", "unix:/tmp/i2c0,server,nowait"]
i2c1 = ["-serial", "unix:/tmp/i2c1,server,nowait"]
i2c2 = ["-serial", "unix:/tmp/i2c2,server,nowait"]

gpio0 = ["-serial", "unix:/tmp/pta,server,nowait"]
gpio1 = ["-serial", "unix:/tmp/ptb,server,nowait"]
gpio2 = ["-serial", "unix:/tmp/ptc,server,nowait"]
gpio3 = ["-serial", "unix:/tmp/ptd,server,nowait"]
gpio4 = ["-serial", "unix:/tmp/pte,server,nowait"]

adc0 = ["-serial", "null"]
adc1 = ["-serial", "null"]

gdb = ["-gdb", "unix:/tmp/qemu-gdb-socket,server,nowait"]

#spi0 = ["-serial", "tcp:127.0.0.1:4444,server,nowait"]
spi0 = ["-serial", "unix:/tmp/spi0,server,nowait"]

plugin = ["-plugin", f"{plugin_path},filename=file.drcov.trace"]

cmd = [
    qemu_bin,
    "-S", *plugin, *gdb,
    "-M", "mk22f",                       # machine (example)
    "-nographic", "-monitor", "unix:/tmp/qemu-monitor,server,nowait",                             # no GUI
    "-kernel", firmware,                      # binary to run
    *uart0, *uart1, *uart2, *uart3, *uart4, *uart5, # uarts
    *i2c0, *i2c1, *i2c2,                                         #i2c
    *gpio0, *gpio1, *gpio2, *gpio3, *gpio4,  # gpios
    *adc0, *adc1,                            #adcs
    *spi0              
]


log_dir = os.path.join(os.path.dirname(__file__), "logs")
os.makedirs(log_dir, exist_ok=True)
qemu_std_log_path = os.path.join(log_dir, "qemu_stdouterr_log.txt")
with open(qemu_std_log_path, "w") as f3:
    print("Running:", " ".join(cmd))
    proc = subprocess.Popen(
        cmd,
        stdin=subprocess.DEVNULL, stdout=f3, stderr=subprocess.STDOUT,
        text=True
    )
    time.sleep(1)
    # ... after you Popen QEMU and sleep(1) ...
    #qemu_monitor = open("/tmp/qemu-monitor", "w")  # or socket.send
    
    uart3_sock = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
    uart3_sock.connect("/tmp/uart3")
    
    # Connect to QEMU monitor
    qemu_monitor = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
    qemu_monitor.connect("/tmp/qemu-monitor")
    
    #uart1_sock = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
    #uart1_sock.connect("/tmp/uart1")
    
    #jar_path = "/mnt/c/Users/rohit/Documents/circuit-simulator/src"
    jar_path = "../circuitsimulator/src"
    #circuit = "epromtestunix"
    circuit = "ECB/ECB_spiflash_eprom_unix"
    
    """
    Run a Java JAR file with arguments, wait for it to finish, and return success/failure.
    """
   # cir_cmd = ["java", ("-Djava.library.path=" + jar_path), 
   #       "-jar", (jar_path + "/circuit.jar"), "--circuit", 
   #       circuit]
    
    cir_cmd = ["../circuitsimulator/src/backend_app"]
    
    qemu_log_path = os.path.join(log_dir, "qemu_debuguart_log.txt")
    cir_log_path = os.path.join(log_dir, "circuit_logs.txt")
    
    
    with open(qemu_log_path, "w") as f1:    
        t = threading.Thread(target=uart_reader, args=(uart3_sock, f1), daemon=True)
        t.start()
        
        print("\nRunning Cir Sim:", " ".join(cir_cmd))
    
        with open(cir_log_path, "w") as f2:
            cir_proc = subprocess.Popen(
                cir_cmd,
                stdin=subprocess.DEVNULL,
                stdout=f2,
                stderr=subprocess.STDOUT,
                text=True
            )
            time.sleep(1)
            cir_sock = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
            cir_sock.connect("/tmp/backendio")
            
            epromcpyAtoB.test(qemu_monitor, uart3_sock, cir_sock, f1, f2, f3)
            
            cir_sock.close()
            # When done, terminate the process
            cir_proc.terminate()  # sends SIGTERM
            #os.remove(config_file_path)
    
            try:
                cir_proc.wait(timeout=5)  # wait for clean exit
               # print("Process exited cleanly")
            except subprocess.TimeoutExpired:
                print("Process did not exit, killing it")
                cir_proc.kill()  # force kill if still running
            #time.sleep(1)
    
    qemu_monitor.sendall(b"quit\n")
    qemu_monitor.close()
    
    #uart1_sock.close()
    uart3_sock.close()

# Step 1: Generate coverage.info
#stats = drcov_to_lcov(
#    trace_file="file.drcov.trace",
#    elf_file=app_elf,
#    out_file="coverage.info",
#    tool_prefix="arm-none-eabi"
#)

stats = drcov_to_lcov(
    trace_file="file.drcov.trace",
    elf_file=app_elf,
    out_file="coverage.info",
    tool_prefix="arm-none-eabi",
    baseline_dirs=["../../flight/debug"],   # 👈 add baseline here
)

print(f"Generated LCOV: {stats}")

exit() #  TODO remove

# Step 2: Run genhtml to create HTML report in 'out' directory
subprocess.run(["genhtml", "coverage.info", "-o", "out"], check=True, stdout=subprocess.DEVNULL)

os.remove("coverage.info")
os.remove("file.drcov.trace")
print("HTML coverage report is in ./out/index.html")
