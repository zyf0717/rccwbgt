"""Check the shared rccwbgt version and any GitHub Actions release tag."""

import json
import os
import re
import tomllib
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


def match(path, pattern):
    result = re.search(pattern, (ROOT / path).read_text(encoding="utf-8"), re.MULTILINE)
    if not result:
        raise SystemExit(f"Version not found in {path}")
    return result[1]


def header_version(path):
    return ".".join(match(path, rf"^#define RCCWBGT_VERSION_{part} (\d+)$")
                    for part in ("MAJOR", "MINOR", "PATCH"))


def main():
    version = tomllib.loads((ROOT / "pyproject.toml").read_text(encoding="utf-8"))["project"]["version"]
    crate = tomllib.loads((ROOT / "Cargo.toml").read_text(encoding="utf-8"))["package"]
    crates = tomllib.loads((ROOT / "Cargo.lock").read_text(encoding="utf-8"))["package"]
    package = json.loads((ROOT / "js/package.json").read_text(encoding="utf-8"))
    lock = json.loads((ROOT / "js/package-lock.json").read_text(encoding="utf-8"))
    versions = {
        "CMakeLists.txt": match("CMakeLists.txt", r"^project\(rccwbgt VERSION (\S+)"),
        "include/rccwbgt.h": header_version("include/rccwbgt.h"),
        "Cargo.toml": crate["version"],
        "Cargo.lock": next(p["version"] for p in crates if p["name"] == crate["name"]),
        "python/rccwbgt/__init__.py": match("python/rccwbgt/__init__.py", r'^__version__ = "([^"]+)"$'),
        "r/DESCRIPTION": match("r/DESCRIPTION", r"^Version: (\S+)$"),
        "r/src/rccwbgt.h": header_version("r/src/rccwbgt.h"),
        "js/package.json": package["version"],
        "js/package-lock.json": lock["version"],
        "js/package-lock.json root package": lock["packages"][""]["version"],
        "CITATION.cff": match("CITATION.cff", r"^version: (\S+)$"),
        "CHANGELOG.md": match("CHANGELOG.md", r"^## (\S+)$"),
    }
    if not re.fullmatch(r"\d+\.\d+\.\d+", version):
        raise SystemExit(f"Expected a final release version, got {version}")
    mismatches = [f"{path} ({value})" for path, value in versions.items() if value != version]
    if mismatches:
        raise SystemExit(f"Expected {version} in {', '.join(mismatches)}")
    if os.environ.get("GITHUB_REF_TYPE") == "tag" and os.environ["GITHUB_REF_NAME"] != f"v{version}":
        raise SystemExit(f"Expected the release tag v{version}")
    print(f"All package versions match {version}")


if __name__ == "__main__":
    main()
