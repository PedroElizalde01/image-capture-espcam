from __future__ import annotations

import argparse
import logging
import os
import time
from typing import List

from http_client import HttpClient
from utils import CaptureFrame, compute_angles, ensure_dir, write_metadata


def setup_logger() -> logging.Logger:
    logger = logging.getLogger("capture_sync")
    logger.setLevel(logging.INFO)
    handler = logging.StreamHandler()
    fmt = logging.Formatter("%(asctime)s | %(levelname)s | %(message)s")
    handler.setFormatter(fmt)
    logger.addHandler(handler)
    return logger


def save_frame(out_dir: str, index: int, angle: int, data: bytes) -> str:
    filename = f"frame_{index:04d}_angle_{angle:03d}.jpg"
    path = os.path.join(out_dir, filename)
    with open(path, "wb") as f:
        f.write(data)
    return filename


def run_capture(
    base_url: str,
    num_images: int,
    settle_ms: int,
    out_dir: str,
    timeout_s: float,
    retries: int,
) -> List[CaptureFrame]:
    logger = logging.getLogger("capture_sync")
    client = HttpClient(base_url=base_url, timeout_s=timeout_s, retries=retries)

    health = client.health()
    logger.info("health ok ip=%s uptime_ms=%s", health.get("ip"), health.get("uptime_ms"))

    ensure_dir(out_dir)
    angles = compute_angles(num_images)

    frames: List[CaptureFrame] = []
    for index, angle in enumerate(angles):
        t0 = time.perf_counter()
        client.set_servo(0 if index == 0 else angle)
        time.sleep(settle_ms / 1000.0)
        img = client.get_jpg()
        t1 = time.perf_counter()
        filename = save_frame(out_dir, index, angle, img)
        capture_ms = int((t1 - t0) * 1000.0)
        frames.append(
            CaptureFrame(
                index=index,
                angle=angle,
                filename=filename,
                bytes=len(img),
                capture_ms=capture_ms,
            )
        )
        logger.info("captured index=%d angle=%d bytes=%d ms=%d", index, angle, len(img), capture_ms)

    return frames


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description="Synchronized ESP32-CAM capture")
    parser.add_argument("--base-url", required=True, help="http://ESP_IP")
    parser.add_argument("--num-images", type=int, required=True, help="number of images (>=2)")
    parser.add_argument("--settle-ms", type=int, default=450, help="servo settle time in ms")
    parser.add_argument("--out-dir", default="frames", help="output directory")
    parser.add_argument("--timeout-s", type=float, default=5.0, help="HTTP timeout seconds")
    parser.add_argument("--retries", type=int, default=3, help="HTTP retries")
    return parser.parse_args()


def main() -> int:
    logger = setup_logger()
    args = parse_args()

    frames = run_capture(
        base_url=args.base_url,
        num_images=args.num_images,
        settle_ms=args.settle_ms,
        out_dir=args.out_dir,
        timeout_s=args.timeout_s,
        retries=args.retries,
    )

    meta_path = os.path.join(args.out_dir, "metadata.json")
    write_metadata(meta_path, args.base_url, args.num_images, args.settle_ms, frames)
    logger.info("metadata written: %s", meta_path)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

