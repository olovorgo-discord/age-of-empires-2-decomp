"""Compare the retail SafeDisc image and a local unwrapped PC candidate."""
from __future__ import annotations

import argparse
from collections import Counter
from math import log2
from pathlib import Path


def entropy(data: bytes) -> float:
    if not data:
        return 0.0
    total = len(data)
    return -sum(count / total * log2(count / total) for count in Counter(data).values())


def merge_ranges(ranges: list[tuple[int, int]], gap: int) -> list[list[int]]:
    merged: list[list[int]] = []
    for start, end in ranges:
        if merged and start <= merged[-1][1] + gap:
            merged[-1][1] = max(merged[-1][1], end)
        else:
            merged.append([start, end])
    return merged


def compare(retail: bytes, unwrapped: bytes, gap: int) -> tuple[int, list[list[int]]]:
    differing = [(index, index + 1) for index, (left, right) in enumerate(zip(retail, unwrapped)) if left != right]
    return sum(bool(left != right) for left, right in zip(retail, unwrapped)), merge_ranges(differing, gap)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--retail", type=Path, default=Path("orig/AGE2_X1_1_0C_EN/age2_x1.icd"))
    parser.add_argument("--unwrapped", type=Path, default=Path("orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe"))
    parser.add_argument("--gap", type=int, default=16)
    parser.add_argument("--top", type=int, default=40)
    args = parser.parse_args()

    retail = args.retail.read_bytes()
    unwrapped = args.unwrapped.read_bytes()
    if len(retail) != len(unwrapped):
        raise SystemExit(f"sizes differ: {args.retail}={len(retail)}, {args.unwrapped}={len(unwrapped)}")

    difference_count, ranges = compare(retail, unwrapped, args.gap)
    print(f"retail={args.retail}")
    print(f"unwrapped={args.unwrapped}")
    print(f"difference_count={difference_count}")
    print(f"difference_ratio={difference_count / len(retail):.8f}")
    print(f"merged_ranges={len(ranges)}")
    ranked = sorted(ranges, key=lambda item: item[1] - item[0], reverse=True)
    for start, end in ranked[: args.top]:
        retail_slice = retail[start:end]
        unwrapped_slice = unwrapped[start:end]
        print(
            f"{start:08X}-{end:08X} "
            f"len={end - start:7} "
            f"retail_entropy={entropy(retail_slice):.3f} "
            f"unwrapped_entropy={entropy(unwrapped_slice):.3f}"
        )


if __name__ == "__main__":
    main()
