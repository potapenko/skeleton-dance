"""Bind local reprints to the same projection and screening as their neighbours."""
import importlib.util
import os
from pathlib import Path
import sys

import projection
from projection import HERE, ROOT, NATIVE
from editorial import stable_digest
from media import sha


def private_module(path):
    """Create a private printer instance. Leave other jobs and imports unchanged."""
    spec = importlib.util.spec_from_file_location(path.stem, path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def revision(unit):
    return HERE / "retakes" / (unit.name + ".py")


def identity(plan, unit, previous, calibration, source):
    base = projection.identity(plan, unit, previous, calibration, source)
    path = revision(unit)
    if not path.exists():
        return base
    code = private_module(path)
    return stable_digest(dict(projection=base, edition=sha(Path(__file__)),
                              window=unit.name, revision=sha(path),
                              inputs=code.inputs(plan, calibration)))


def player(plan, unit, work, calibration, size=NATIVE, *, empty=False):
    path = revision(unit)
    draw = getattr(private_module(path), "player", projection.player) if path.exists() else projection.player
    return draw(plan, unit, work, calibration, size, empty=empty)


def printer():
    # Use the original implementation of every check, including the two
    # independent reads of the current programme at the end of a print.
    job = private_module(HERE / "print.py")
    job.identity = identity
    job.player = player
    return job


def render(plan, unit, *args):
    job = printer()
    path = revision(unit)
    if path.exists():
        encode = getattr(private_module(path), "encode_part", None)
        if encode:
            # Only this window owns this encoder. Keep the calibrated
            # drawing, both witnesses, chunk verification and join intact.
            job.night = private_module(ROOT / "colour" / "print.py")
            job.night.encode_part = encode
    return job.render(plan, unit, *args)


if __name__ == "__main__":
    os.umask(0o077)
    driver = printer()
    driver.render = render
    try:
        driver.main()
    except (ValueError, RuntimeError, OSError, TimeoutError, MemoryError) as exc:
        sys.exit(str(exc))
