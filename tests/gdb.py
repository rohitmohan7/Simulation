# simple_gdb.py
import os, subprocess, select, time

class SimpleGDB:
    """
    Minimal: start gdb with ONLY
      -ex "target extended-remote | stdbuf -i0 -o0 -e0 socat - 'UNIX-CONNECT:/tmp/qemu-gdb-socket'"
    No prompt reliance. Sync via `echo` sentinels.
    """
    def __init__(self, unix_sock="/tmp/qemu-gdb-socket", gdb_bin="gdb-multiarch", timeout=20.0):
        self.timeout = timeout
        self.proc = subprocess.Popen(
            [
                gdb_bin,
                "-ex",
                f"target extended-remote | stdbuf -i0 -o0 -e0 socat - 'UNIX-CONNECT:{unix_sock}'",
            ],
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
            bufsize=1,
        )
        # Initial sync: print a READY marker and wait for it (no prompt needed).
        self._send("echo __READY__\\n")
        self._wait_for("__READY__", timeout=self.timeout)

    # -------- internals --------
    def _send(self, s: str):
        if self.proc.poll() is not None:
            raise RuntimeError("GDB exited")
        self.proc.stdin.write(s if s.endswith("\n") else s + "\n")
        self.proc.stdin.flush()

    def _wait_for(self, token: str, timeout: float):
        out, end = self.proc.stdout, time.time() + timeout
        buf = ""
        while time.time() < end:
            r, _, _ = select.select([out], [], [], max(0, end - time.time()))
            if not r:
                continue
            ch = out.read(1)
            if not ch:  # EOF
                break
            buf += ch
            if token in buf:
                return buf
        raise TimeoutError(f"GDB timeout waiting for '{token}'. Got:\n{buf}")

    # -------- public API --------
    def cmd(self, line: str, timeout: float | None = None) -> str:
        """
        Send one GDB console command. We fence it with an __END__ token and wait for it.
        This does NOT rely on '(gdb)' prompt.
        """
        endtok = "__END__"
        # Send command + echo end marker
        self._send(line.rstrip("\n"))
        self._send(f"echo {endtok}\\n")
        # Read until we see the end marker
        out = self._wait_for(endtok, timeout or self.timeout)
        return out.replace(endtok, "")

    def restore_binary(self, bin_path: str, addr: int) -> str:
        bin_path = os.path.abspath(bin_path)
        return self.cmd(f'restore "{bin_path}" binary 0x{addr:x}')

    def quit(self):
        try:
            self.cmd("quit", timeout=2.0)
        except Exception:
            pass
        try:
            self.proc.terminate()
        except Exception:
            pass
