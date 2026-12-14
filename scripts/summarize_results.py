#!/usr/bin/env python3
"""Summarize a member's five raw benchmark CSVs using sample standard deviation."""
import csv
import statistics
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
RAW = ROOT / "results" / "raw"
SUMMARY = ROOT / "results" / "summary"


def load_groups(filename, key_fields, metric_fields, units):
    path = RAW / filename
    if not path.is_file():
        raise FileNotFoundError(f"Missing raw result file: {path}")
    groups = defaultdict(list)
    with path.open(newline="", encoding="utf-8") as stream:
        lines = stream.readlines()
    required = {"program", *key_fields, *metric_fields}
    header_index = None
    for index, line in enumerate(lines):
        columns = next(csv.reader([line]), [])
        if required.issubset(columns):
            header_index = index
            break
    if header_index is None:
        raise ValueError(f"{filename}: could not find the expected CSV header")
    for row in csv.DictReader(lines[header_index:]):
        if not row.get("program"):
            continue
        try:
            key = tuple(row[field] for field in key_fields)
            for metric in metric_fields:
                groups[(key, metric)].append(float(row[metric]))
        except (KeyError, TypeError, ValueError) as error:
            raise ValueError(f"{filename}: invalid result row {row}") from error
    output = []
    for (key, metric), values in groups.items():
        if len(values) != 5:
            raise ValueError(f"{filename}: expected 5 trials for {key} / {metric}; found {len(values)}")
        settings = ";".join(f"{field}={value}" for field, value in zip(key_fields, key))
        output.append({
            "source_file": filename,
            "program": Path(filename).stem.split("_", 1)[1],
            "settings": settings,
            "metric": metric,
            "trials": len(values),
            "mean": f"{statistics.mean(values):.9f}",
            "sample_stddev": f"{statistics.stdev(values):.9f}",
            "unit": units[metric],
        })
    return output


def main(member):
    matrix_file = RAW / f"{member}_matrix.csv"
    memory_file = RAW / f"{member}_memory.csv"
    matrix_metric = "seconds_per_multiply" if matrix_file.is_file() and "seconds_per_multiply" in matrix_file.read_text(encoding="utf-8") else "seconds"
    memory_metric = "seconds_per_pass" if memory_file.is_file() and "seconds_per_pass" in memory_file.read_text(encoding="utf-8") else "seconds"
    datasets = [
        (f"{member}_matrix.csv", ("size",), (matrix_metric,), {matrix_metric: "seconds/multiply" if matrix_metric != "seconds" else "seconds"}),
        (f"{member}_primes.csv", ("threads",), ("seconds",), {"seconds": "seconds"}),
        (f"{member}_graphics.csv", ("balls",), ("fps",), {"fps": "frames/second"}),
        (f"{member}_memory.csv", ("order", "size"), (memory_metric,), {memory_metric: "seconds/pass" if memory_metric != "seconds" else "seconds"}),
        (f"{member}_files.csv", ("file_count",), ("create_seconds", "delete_seconds"),
         {"create_seconds": "seconds", "delete_seconds": "seconds"}),
    ]
    rows = []
    for filename, keys, metrics, units in datasets:
        rows.extend(load_groups(filename, keys, metrics, units))
    out = SUMMARY / f"{member}_summary.csv"
    out.parent.mkdir(parents=True, exist_ok=True)
    with out.open("w", newline="", encoding="utf-8") as stream:
        fields = ("source_file", "program", "settings", "metric", "trials", "mean", "sample_stddev", "unit")
        writer = csv.DictWriter(stream, fieldnames=fields)
        writer.writeheader()
        writer.writerows(rows)
    print(f"Wrote {len(rows)} summary rows to {out.relative_to(ROOT)}")


if __name__ == "__main__":
    if len(sys.argv) != 2 or not sys.argv[1].strip() or "/" in sys.argv[1] or "\\" in sys.argv[1]:
        raise SystemExit(f"Usage: {Path(sys.argv[0]).name} 'Full Name' (as listed in report/device-specifications.md)")
    main(sys.argv[1])
