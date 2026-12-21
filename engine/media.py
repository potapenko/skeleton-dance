"""One bounded CPU stage on the production Mac. No private paths in the lock."""
from contextlib import contextmanager
import fcntl
import hashlib
import json
import os
from pathlib import Path
import signal
import subprocess as sp
import sys
import time

ROOT = Path(__file__).resolve().parent.parent

@contextmanager
def media_slot(directory=ROOT):
    """Share the in-use directory inode, leaving no permanent lock file."""
    fd = os.open(directory, os.O_RDONLY)
    try:
        try:
            fcntl.flock(fd, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except BlockingIOError as exc:
            raise RuntimeError("waiting_resource: another picture job owns this workspace") from exc
        yield
    finally:
        os.close(fd)


CPU = ["ffmpeg", "-nostdin", "-xerror", "-n", "-v", "error",
       "-threads", "1", "-filter_threads", "1", "-filter_complex_threads", "1"]
LOCAL = ["-protocol_whitelist", "file", "-i"]
PROBE = ["ffprobe", "-v", "error", "-threads", "1", "-protocol_whitelist", "file"]


def pressure():
    if sys.platform != "darwin":
        return 1
    return int(sp.check_output(["sysctl", "-n", "kern.memorystatus_vm_pressure_level"], timeout=5))


def compute(cmd, seconds, *, stdin=None, stdout=None, small=False):
    # Only the measured low-memory stages (including the separate native
    # printer and encoder) can start under a warning, with a tighter cap.
    start = time.monotonic()
    level, peak = pressure(), 0
    if level > (2 if small else 1):
        raise MemoryError("Wait for lower memory pressure")
    limit = (160 if small and level != 1 else 880) * 1024
    p = sp.Popen(cmd, start_new_session=True, stdout=stdout, stdin=stdin)
    try:
        while True:
            left = seconds - (time.monotonic() - start)
            if left <= 0:
                raise TimeoutError(f"{cmd[0]} exceeded {seconds} seconds")
            try:
                code = p.wait(timeout=min(left, .36 if not peak else 5))
                if code:
                    raise sp.CalledProcessError(code, cmd)
                return
            except sp.TimeoutExpired:
                pass
            current = pressure()
            if current > level:
                raise MemoryError("Memory pressure increased")
            level = current
            if sys.platform == "darwin":
                ps = sp.run(["ps", "-g", str(p.pid), "-o", "pgid=,rss="], timeout=5,
                            text=True, capture_output=True)
                rss = sum(int(r) for pg, r in (row.split() for row in ps.stdout.splitlines())
                          if int(pg) == p.pid)
                peak = max(peak, rss)
                if peak > limit:
                    raise MemoryError(f"Sampled {peak//1024} MiB on {cmd[0]}")
    finally:
        if p.poll() is None:
            os.killpg(p.pid, signal.SIGTERM)
            try:
                p.wait(timeout=4)
            except sp.TimeoutExpired:
                os.killpg(p.pid, signal.SIGKILL)
                p.wait(timeout=5)
        print(Path(cmd[0]).name, round(time.monotonic()-start, 2), "s",
              f"{peak//1024} MiB sampled" if peak else "short stage", flush=True)


def uncached(stream):
    if sys.platform == "darwin":
        fcntl.fcntl(stream.fileno(), fcntl.F_NOCACHE, 1)
    return stream


def sha(path):
    with uncached(path.open("rb")) as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def streams(path):
    return json.loads(sp.check_output(PROBE+["-show_streams", "-of", "json", path],
                                      timeout=20))["streams"]


def packets(path, channel):
    return json.loads(sp.check_output(PROBE+["-select_streams", channel,
        "-show_entries", "packet=pts,dts,duration,data_hash", "-show_data_hash", "sha256",
        "-of", "json", path], timeout=80))["packets"]
