#!/usr/bin/env python3
"""Stream the graphics benchmark and update that member's GPU fields from its CSV."""
import csv
import os
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DEVICE_FILE = ROOT / "report" / "device-specifications.md"


def run(member, executable):
    process = subprocess.Popen(
        [executable], stdout=subprocess.PIPE, stderr=None, text=True, bufsize=1
    )
    header = None
    gpu_values = None
    assert process.stdout is not None
    for line in process.stdout:
        sys.stdout.write(line)
        sys.stdout.flush()
        try:
            values = next(csv.reader([line]))
        except csv.Error:
            continue
        if "installed_gpus" in values and "active_gpu" in values:
            header = values
            continue
        if header and values and values[0] == "bouncing_balls":
            row = dict(zip(header, values))
            gpu_values = (row.get("installed_gpus", "unknown"), row.get("active_gpu", "unknown"))
            break

    # Continue streaming any remaining trial output after capturing GPU metadata.
    for line in process.stdout:
        sys.stdout.write(line)
        sys.stdout.flush()
    return_code = process.wait()
    if return_code != 0:
        return return_code
    if gpu_values is None:
        print("Could not read GPU fields from the graphics CSV output; specs row was not changed.", file=sys.stderr)
        return 1

    update_device_table(member, *gpu_values)
    print(f"Updated Installed GPU(s) and GPU used for {member} in {DEVICE_FILE.relative_to(ROOT)}", file=sys.stderr)
    return 0


def update_device_table(member, installed_gpus, active_gpu):
    original = DEVICE_FILE.read_text(encoding="utf-8")
    updated_lines = []
    found = False
    for line in original.splitlines(keepends=True):
        stripped = line.strip()
        if stripped.startswith("|") and not stripped.startswith("| ---"):
            cells = [cell.strip() for cell in stripped.strip("|").split("|")]
            if cells and cells[0] == member:
                if len(cells) < 10:
                    raise ValueError("Device specification table does not have the expected columns")
                cells[5] = installed_gpus.replace("|", "/")
                cells[6] = active_gpu.replace("|", "/")
                line = "| " + " | ".join(cells) + " |\n"
                found = True
        updated_lines.append(line)
    if not found:
        raise ValueError(f"No device table row found for {member!r}")

    with tempfile.NamedTemporaryFile(
        "w", encoding="utf-8", dir=DEVICE_FILE.parent, delete=False
    ) as temporary:
        temporary.write("".join(updated_lines))
        temp_path = Path(temporary.name)
    os.replace(temp_path, DEVICE_FILE)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit(f"Usage: {Path(sys.argv[0]).name} 'Full Member Name' path/to/graphics_benchmark")
    try:
        raise SystemExit(run(sys.argv[1], sys.argv[2]))
    except (OSError, ValueError) as error:
        print(f"GPU device table update failed: {error}", file=sys.stderr)
        raise SystemExit(1)
