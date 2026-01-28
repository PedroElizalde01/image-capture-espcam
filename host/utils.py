from __future__ import annotations

import json
import os
import time
from dataclasses import dataclass
from typing import Iterable, List


@dataclass(frozen=True)
class CaptureFrame:
    index: int
    angle: int
    filename: str
    bytes: int
    capture_ms: int


def ensure_dir(path: str) -> None:
    os.makedirs(path, exist_ok=True)


def compute_angles(num_images: int) -> List[int]:
    if num_images < 2:
        raise ValueError("num_images must be >= 2 to include 0 and 180")
    step = 180.0 / (num_images - 1)
    angles = [int(round(i * step)) for i in range(num_images)]
    angles[0] = 0
    angles[-1] = 180
    return angles


def now_iso() -> str:
    return time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())


def write_metadata(
    path: str,
    base_url: str,
    num_images: int,
    settle_ms: int,
    frames: Iterable[CaptureFrame],
) -> None:
    payload = {
        "timestamp": now_iso(),
        "base_url": base_url,
        "num_images": num_images,
        "settle_ms": settle_ms,
        "frames": [
            {
                "index": f.index,
                "angle": f.angle,
                "filename": f.filename,
                "bytes": f.bytes,
                "capture_ms": f.capture_ms,
            }
            for f in frames
        ],
    }
    with open(path, "w", encoding="utf-8") as f:
        json.dump(payload, f, indent=2)

