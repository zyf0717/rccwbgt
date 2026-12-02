"""Stage the canonical sources and build a standalone R source tarball."""

import argparse
import shutil
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path, help="directory for the source tarball")
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)

    with TemporaryDirectory() as directory:
        package = Path(directory) / "rccwbgt"
        shutil.copytree(root / "r", package,
                        ignore=shutil.ignore_patterns("*.o", "*.so", "*.dll", "*.dylib"))
        for source in ("include/rccwbgt.h", "src/model.h", "src/rccwbgt.c"):
            shutil.copy2(root / source, package / "src")
        shutil.copy2(root / "tests/station.csv", package / "tests")
        license_dir = package / "inst" / "LICENSES"
        license_dir.mkdir(parents=True)
        shutil.copy2(root / "LICENSE", license_dir / "Apache-2.0.txt")
        subprocess.run(["R", "CMD", "build", str(package)], cwd=output, check=True)


if __name__ == "__main__":
    main()
