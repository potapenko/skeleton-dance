"""Check the private source of the mallet score before starting a projection."""
import argparse
import hashlib
import os
import sys
import subprocess
import tempfile
from pathlib import Path

EXPECTED = "d8d393b5ba77b3d26ade1c2054d2bb2d8fcb10bef61ddeb03a4e5bab8afe2cc6"
INPUTS = {
    "original.mkv": "c7bea774a5909edd5ad09a004da2d4bde0433ae0f630d6c9019ce194a43bc201",
    "timeline.csv": "4bee3840bb27b2f33f55f9930d4a9f8560bba3c07bea402787e167b7e54367e0",
    "measure.py": "cfd66f8d4beb4df315bcd2bfc92e31c89202f5051125255a6fa31aba95d00ccb",
    "grips.py": "35a063d32181fc3c82fde936d8194ddd17c57fbbca42c0c1b3b54d1f13e53c65",
    "build.py": "e43125cd7d3cacacee5f8cd70c16e84b28664aa5eb36675d3fb4e2b3c8daf106",
    "bezier.py": "5fb6125073d842250b45baed8fe69cadb4020e97bc26622ba2a2414c94c77601",
    "isolate.py": "37ac1ed790562b7a2b925ffb1285a4b0b60b195bd11bc16c40cd477fc5bc566b",
    "ledger.py": "97bea57c3a4c4e06c0465971fdd4ce57bb9f3a96a115632077c1efb75e3beb07",
    "phrasing.py": "989f572bd907c18057ab1d697a251cbef7f79b1b32ce8f0a2c6a746e9b83db04",
    "retouch.py": "8d55dd4e7edd5c7093dc6aba54723d1a0f49e9ac30412595a09c5594cda9c97c",
    "swing.txt": "57ff6319cf038e9ea5f974d7083385ef19edf49ac67c813cf846f3b90a2f43a8",
    "ticks.txt": "765ccf376930bd48354729e773558c0c87379361ca213800d8dcb8b8ff2a4f90",
    "counts.json": "9b9ab17a5f6417d5762789025f75a533441049c2407b93ca7ff62b2bb6cf1fa6",
}


def digest(path):
    with path.open("rb") as f:
        return hashlib.file_digest(f, "sha256").hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--packet", required=True, type=Path)
    parser.add_argument("--rebuild", action="store_true")
    args = parser.parse_args()
    root = Path(os.environ["WORK"]).resolve() / "w23-study"
    pack = root / "poses.bin"
    for name, identity in INPUTS.items():
        path = (args.packet if name in {"original.mkv", "timeline.csv"} else root) / name
        if digest(path) != identity:
            raise SystemExit("Different input " + name)
    if args.rebuild:
        with tempfile.TemporaryDirectory(dir=root, prefix="measuring-") as folder:
            output = Path(folder) / "poses.bin"
            env = dict(os.environ, OUTPUT=str(output), PACKET=str(args.packet.resolve()), R=folder)
            subprocess.run([sys.executable, "-B", root / "build.py"], env=env, check=True)
            if digest(output) != EXPECTED:
                raise SystemExit("The camera measurement has changed")
            if not pack.exists():
                output.rename(pack)
    if digest(pack) != EXPECTED:
        raise SystemExit("Different private drawing for w23")
    print("Measurement identity confirmed", EXPECTED)


if __name__ == "__main__":
    main()
