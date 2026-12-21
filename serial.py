"""Run one bounded calibration or isolated drawing job on the shared CPU."""
from pathlib import Path
import contextlib
import os
import sys

root=Path(__file__).resolve().parent
sys.path.insert(0,str(root/"engine"))
from media import compute,media_slot


def main():
    if len(sys.argv)<3 or not sys.argv[1].isdecimal() or not 1<=int(sys.argv[1])<=2400:
        raise SystemExit("Usage: python3 -B serial.py SECONDS COMMAND [ARG ...]")
    os.umask(0o077)
    for key in ("OPENBLAS_NUM_THREADS","OMP_NUM_THREADS","VECLIB_MAXIMUM_THREADS",
                "MKL_NUM_THREADS","RAYON_NUM_THREADS"):
        os.environ[key]="1"
    os.environ["OPENCV_FOR_THREADS_NUM"]="0"
    os.environ["PYTHONDONTWRITEBYTECODE"]="1"
    # The child may emit raw picture bytes on its standard output.
    with media_slot(root),contextlib.redirect_stdout(sys.stderr):
        compute(sys.argv[2:],int(sys.argv[1]),small=True)


if __name__=="__main__":
    try:main()
    except (MemoryError,RuntimeError,TimeoutError) as exc:raise SystemExit(str(exc)) from exc
