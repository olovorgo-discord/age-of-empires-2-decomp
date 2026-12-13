#!/usr/bin/env python3
"""Verify the three local The Conquerors 1.0c PC reference binaries."""

from __future__ import annotations

import hashlib
from pathlib import Path

REFERENCES = {
    "age2_x1.exe": {
        "sha1": "c95a1e8c8b2ff5865e057ff5ba3cc8f089006894",
        "sha256": "83f79c176160c2f246bb61adbae665753aff66dcfb72011fbe9d8d5f225e6b9f",
        "size": 344863,
        "role": "retail SafeDisc loader",
    },
    "age2_x1.icd": {
        "sha1": "a9f78a09d7ae1b3f98b66a752a1dbd5beeb5edd4",
        "sha256": "a57ee3b6b2a0e5ac566db215f846e73fc659e69fa0caaf72e111167777514e11",
        "size": 2699309,
        "role": "retail SafeDisc-protected game image",
    },
    "age2_x1.unwrapped.exe": {
        "sha1": "f31b1a6d946d60a811dda90360748531ed48309d",
        "sha256": "dc237d160e4f556b2202c483ca88ed598a212159984e8fa8ab59a624b674c05e",
        "size": 2699309,
        "role": "readable local 1.0c game image",
    },
}


def digest(path: Path, algorithm: str) -> str:
    hasher = hashlib.new(algorithm)
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            hasher.update(chunk)
    return hasher.hexdigest()


def main() -> None:
    root = Path("orig") / "AGE2_X1_1_0C_EN"
    failures = []

    for filename, expected in REFERENCES.items():
        path = root / filename
        if not path.is_file():
            failures.append(f"missing {path}")
            continue

        actual_size = path.stat().st_size
        if actual_size != expected["size"]:
            failures.append(f"{path} has size {actual_size}, expected {expected['size']}")

        for algorithm, expected_hash in (("sha1", expected["sha1"]), ("sha256", expected["sha256"])):
            actual_hash = digest(path, algorithm)
            if actual_hash != expected_hash:
                failures.append(
                    f"{path} has {algorithm} {actual_hash}, expected {expected_hash}"
                )
            else:
                print(f"VERIFIED {filename} {algorithm.upper()} {actual_hash}")

    if failures:
        for failure in failures:
            print(f"ERROR {failure}")
        raise SystemExit(1)

    print("All local The Conquerors 1.0c reference binaries match the pinned digests.")


if __name__ == "__main__":
    main()
