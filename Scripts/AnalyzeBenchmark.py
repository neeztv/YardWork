import argparse
import csv
import json
import math
import statistics
from pathlib import Path


def percentile(values, fraction):
    ordered = sorted(values)
    offset = (len(ordered) - 1) * fraction
    lower = math.floor(offset)
    upper = math.ceil(offset)
    return ordered[lower] + (ordered[upper] - ordered[lower]) * (offset - lower)


def slowest_fps(frame_times, fraction):
    count = max(1, math.ceil(len(frame_times) * fraction))
    slowest = sorted(frame_times, reverse=True)[:count]
    return 1000.0 / statistics.mean(slowest)


def analyze(frame_times):
    if len(frame_times) < 120:
        raise ValueError("At least 120 valid frame samples are required")

    if any(not math.isfinite(t) or t <= 0 for t in frame_times):
        raise ValueError("Frame times must be positive and finite")

    return {
        "frames": len(frame_times),
        "duration_seconds": round(sum(frame_times) / 1000.0, 3),
        "average_fps": round(1000.0 / statistics.mean(frame_times), 2),
        "one_percent_low_fps": round(slowest_fps(frame_times, 0.01), 2),
        "point_one_percent_low_fps": round(slowest_fps(frame_times, 0.001), 2),
        "average_frame_ms": round(statistics.mean(frame_times), 3),
        "median_frame_ms": round(statistics.median(frame_times), 3),
        "p95_frame_ms": round(percentile(frame_times, 0.95), 3),
        "p99_frame_ms": round(percentile(frame_times, 0.99), 3),
        "worst_frame_ms": round(max(frame_times), 3),
        "frames_above_8_33ms_percent": round(
            100.0 * sum(t > 1000.0 / 120.0 for t in frame_times)
            / len(frame_times), 2
        ),
        "frames_above_16_67ms_percent": round(
            100.0 * sum(t > 1000.0 / 60.0 for t in frame_times)
            / len(frame_times), 2
        ),
        "frames_above_33_33ms": sum(t > 1000.0 / 30.0 for t in frame_times),
        "average_120fps_target_met": statistics.mean(frame_times) <= 1000.0 / 120.0
    }


def load_samples(path, column, warmup):
    samples = []
    elapsed = 0.0
    rejected = 0

    with path.open("r", encoding="utf-8-sig", newline="") as stream:
        reader = csv.DictReader(stream)
        if not reader.fieldnames or column not in reader.fieldnames:
            raise ValueError(
                f"Column {column!r} missing. Available: {reader.fieldnames}"
            )

        for row in reader:
            try:
                value = float(row[column])
            except (TypeError, ValueError):
                rejected += 1
                continue

            if not math.isfinite(value) or value <= 0:
                rejected += 1
                continue

            elapsed += value / 1000.0
            if elapsed > warmup:
                samples.append(value)

    return samples, rejected


def main():
    parser = argparse.ArgumentParser(
        description="Analyze Unreal Engine frame time CSV data in milliseconds."
    )
    parser.add_argument("csv_path", type=Path)
    parser.add_argument("--column", default="FrameTime")
    parser.add_argument("--warmup", type=float, default=5.0)
    parser.add_argument("--preset", default="unspecified")
    parser.add_argument("--resolution", default="unspecified")
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()

    if args.warmup < 0:
        parser.error("Warmup must not be negative")

    samples, rejected = load_samples(
        args.csv_path, args.column, args.warmup
    )

    result = analyze(samples)
    result["preset"] = args.preset
    result["resolution"] = args.resolution
    result["warmup_seconds"] = args.warmup
    result["rejected_rows"] = rejected
    result["source"] = args.csv_path.name

    report = json.dumps(result, ensure_ascii=False, indent=2)
    print(report)

    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        with args.output.open("x", encoding="utf-8") as stream:
            stream.write(report + "\n")


if __name__ == "__main__":
    main()
