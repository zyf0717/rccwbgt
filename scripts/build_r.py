"""Check or sync R package sources and build the standalone tarball."""

import argparse
import shutil
import subprocess
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
R_SOURCES = {
    "include/rccwbgt.h": "r/src/rccwbgt.h",
    "src/model.h": "r/src/model.h",
    "src/rccwbgt.c": "r/src/rccwbgt.c",
    "tests/station.csv": "r/tests/station.csv",
    "LICENSE": "r/inst/LICENSES/Apache-2.0.txt",
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", nargs="?", type=Path, help="directory for the source tarball")
    parser.add_argument("--sync", action="store_true", help="refresh files included by R-universe")
    args = parser.parse_args()
    if not args.sync and args.output is None:
        parser.error("supply an output directory or --sync")

    for source, destination in R_SOURCES.items():
        source_path = ROOT / source
        destination_path = ROOT / destination
        if args.sync:
            destination_path.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(source_path, destination_path)
        elif not destination_path.is_file() or source_path.read_bytes() != destination_path.read_bytes():
            raise SystemExit(f"{destination} is out of date. Run python scripts/build_r.py --sync.")

    if args.output is not None:
        output = args.output.resolve()
        output.mkdir(parents=True, exist_ok=True)
        subprocess.run(["R", "CMD", "build", str(ROOT / "r")], cwd=output, check=True)


if __name__ == "__main__":
    main()
