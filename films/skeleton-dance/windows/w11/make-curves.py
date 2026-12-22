"""Rebuild a private w11 survey from the assigned negative and hand annotations."""
import argparse
import hashlib
from pathlib import Path
import subprocess
import sys
import tempfile

NEGATIVE = "c6558c8c22f8f011e5d77a82297a5998f2f15487c216a740f3ffd69b4f0ebc34"
PLANES = "a6285bb17577aa59420855d9b46015b03e73b9a1756b065b25021a083ebd614c"


def digest(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def decode(packet, cache):
    movie = packet / "original.mkv"
    if digest(movie) != NEGATIVE:
        raise ValueError("Unexpected w11 original")
    subprocess.run([
        "ffmpeg", "-v", "error", "-nostdin", "-xerror", "-n",
        "-threads", "1", "-filter_threads", "1", "-filter_complex_threads", "1",
        "-protocol_whitelist", "file", "-i", str(movie), "-an", "-pix_fmt", "gray",
        "-threads:v", "1", "-fps_mode", "passthrough", "-f", "rawvideo", str(cache),
    ], check=True, timeout=60)
    if digest(cache) != PLANES:
        raise ValueError("Changed camera samples")


def make(packet, study, output):
    if output.resolve().is_relative_to(Path(__file__).resolve().parents[4]):
        raise ValueError("Keep measured art outside the source checkout")
    if output.exists():
        raise ValueError("Choose a new private curve file")
    with tempfile.TemporaryDirectory(prefix="w11-survey-") as temp:
        folder = Path(temp)
        cache = folder / "negative.y"
        decode(packet, cache)
        survey = Path(__file__).with_name("measurements.py")
        result = folder / "result"
        # Release the measurement arrays between short groups of poses.
        with result.open("xb") as data:
            for index in range(0, 103, 4):
                part = folder / f"pose-{index}"
                subprocess.run([sys.executable, "-B", survey, cache, study, part,
                                str(index)], check=True, timeout=60)
                data.write(part.read_bytes())
            pan = {}
            for line in (folder / "pan").read_text().splitlines():
                n, x, y = map(int, line.split())
                pan[n] = (x, y)
            placements = sorted((folder / "placements").read_text().splitlines())
            if len(placements) != 205:
                raise ValueError("Missing w11 anchors or lookahead")
            for j, line in enumerate(placements):
                n, k, i, u, v = map(int, line.split())
                if n != 2554+j:
                    raise ValueError("Out of order exposure")
                data.write(f"{n} {k} {pan[i][0]} {pan[i][1]} {u} {v}\n".encode("ascii"))
        check = 14695981039346656037
        for x in result.read_bytes():
            check = ((check ^ x) * 1099511628211) % (2**64)
        print("SHA-256", digest(result), "runtime check", hex(check))
        with output.open("xb") as file:
            file.write(result.read_bytes())


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--packet", required=True, type=Path)
    parser.add_argument("--study", required=True, type=Path)
    parser.add_argument("--out", required=True, type=Path)
    args = parser.parse_args()
    make(args.packet, args.study, args.out)
