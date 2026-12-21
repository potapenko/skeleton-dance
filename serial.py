"""Run one bounded calibration or isolated drawing job on the shared CPU."""
from pathlib import Path
import argparse
import contextlib
import fcntl
import os
import signal
import sys

root=Path(__file__).resolve().parent
sys.path.insert(0,str(root/"engine"))
from media import compute,media_slot


@contextlib.contextmanager
def reserve(wait):
    """Wait on the workflow's directory inode. Never run the job on timeout."""
    if not wait:
        with media_slot(root):yield
        return
    def expired(*args):
        raise TimeoutError("waiting_resource: the picture job is still active")
    fd=os.open(root,os.O_RDONLY)
    try:
        before=signal.signal(signal.SIGALRM,expired)
        try:
            signal.alarm(wait)
            fcntl.flock(fd,fcntl.LOCK_EX)
        finally:
            signal.alarm(0)
            signal.signal(signal.SIGALRM,before)
        yield
    finally:
        os.close(fd)


def main():
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--wait",type=int,default=0,help="Maximum seconds to wait for the shared CPU")
    cli.add_argument("seconds",type=int,help="Maximum job runtime after acquiring the lane")
    cli.add_argument("command",nargs=argparse.REMAINDER)
    args=cli.parse_args()
    if not args.command or not 1<=args.seconds<=2400 or not 0<=args.wait<=150:
        cli.error("Supply a command, 1–2400 runtime seconds and 0–150 wait seconds")
    os.umask(0o077)
    for key in ("OPENBLAS_NUM_THREADS","OMP_NUM_THREADS","VECLIB_MAXIMUM_THREADS",
                "MKL_NUM_THREADS","RAYON_NUM_THREADS"):
        os.environ[key]="1"
    os.environ["OPENCV_FOR_THREADS_NUM"]="0"
    os.environ["PYTHONDONTWRITEBYTECODE"]="1"
    # The child may emit raw picture bytes on its standard output.
    with reserve(args.wait),contextlib.redirect_stdout(sys.stderr):
        compute(args.command,args.seconds,small=True)


if __name__=="__main__":
    try:main()
    except (MemoryError,RuntimeError,TimeoutError) as exc:raise SystemExit(str(exc)) from exc
