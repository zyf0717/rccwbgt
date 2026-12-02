"""Verify the TestPyPI release against CI artifacts and download its Linux wheel."""

import hashlib
import json
import subprocess
import sys
import time
from pathlib import Path
from urllib.error import URLError
from urllib.request import urlopen


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def wait_for(check, error_message):
    for attempt in range(12):
        if check():
            return
        if attempt < 11:
            time.sleep(10)
    raise SystemExit(error_message)


def main(version):
    expected = {path.name: digest(path) for path in Path("dist").iterdir() if path.is_file()}
    release_url = f"https://test.pypi.org/pypi/rccwbgt/{version}/json"

    def published_matches():
        try:
            with urlopen(release_url, timeout=10) as response:
                published = {file["filename"]: file["digests"]["sha256"]
                             for file in json.load(response)["urls"]}
        except (URLError, TimeoutError):
            return False
        return published == expected

    wait_for(published_matches, "TestPyPI file list or hashes differ from the CI artifacts.")

    download = [
        sys.executable, "-m", "pip", "download", "--index-url", "https://test.pypi.org/simple/",
        "--only-binary=:all:", "--no-cache-dir", "--no-deps", "--dest", "testpypi",
        f"rccwbgt=={version}",
    ]
    wait_for(lambda: subprocess.run(download, check=False).returncode == 0,
             "The TestPyPI wheel did not become available.")

    wheels = list(Path("testpypi").glob("*.whl"))
    if len(wheels) != 1 or digest(wheels[0]) != expected.get(wheels[0].name):
        raise SystemExit("The downloaded wheel differs from the CI artifact.")
    print(f"Verified {len(expected)} TestPyPI files and downloaded {wheels[0].name}")


if __name__ == "__main__":
    main(sys.argv[1])
