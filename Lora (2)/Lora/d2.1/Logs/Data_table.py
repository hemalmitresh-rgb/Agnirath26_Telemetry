"""
jsonl_to_csv.py
---------------
Converts a telemetry JSONL log that contains two packet types into a single CSV.

Packet types detected automatically by their unique keys:
  - FAST packet  (~2 s cadence): main telemetry (voltage, current, velocity, flags, …)
  - SLOW packet  (~10 s cadence): BMS cell voltages, temperatures, cabin sensors

Strategy
--------
Rows are ordered by _rx_time.
FAST rows are written every time they arrive; SLOW-only fields are forward-filled
(last known value carried forward) so every output row has a complete set of columns.
"""

# python jsonl_to_csv.py input.jsonl output.csv

import json
import csv
from pathlib import Path

# ── Column sets that identify each packet type ────────────────────────────────

# Keys present only in the SLOW (low-frequency) packet
SLOW_ONLY_KEYS = {
    "CMU1_Cell0_Voltage", "CMU1_Cell1_Voltage", "CMU1_Cell2_Voltage", "CMU1_Cell3_Voltage",
    "CMU1_Cell4_Voltage", "CMU1_Cell5_Voltage", "CMU1_Cell6_Voltage", "CMU1_Cell7_Voltage",
    "CMU1_Temp",
    "CMU2_Cell0_Voltage", "CMU2_Cell1_Voltage", "CMU2_Cell2_Voltage", "CMU2_Cell3_Voltage",
    "CMU2_Cell4_Voltage", "CMU2_Cell5_Voltage", "CMU2_Cell6_Voltage", "CMU2_Cell7_Voltage",
    "CMU2_Temp",
    "CMU3_Cell0_Voltage", "CMU3_Cell1_Voltage", "CMU3_Cell2_Voltage", "CMU3_Cell3_Voltage",
    "CMU3_Cell4_Voltage", "CMU3_Cell5_Voltage", "CMU3_Cell6_Voltage", "CMU3_Cell7_Voltage",
    "CMU3_Temp",
    "CMU4_Cell0_Voltage", "CMU4_Cell1_Voltage", "CMU4_Cell2_Voltage", "CMU4_Cell3_Voltage",
    "CMU4_Cell4_Voltage", "CMU4_Cell5_Voltage", "CMU4_Cell6_Voltage", "CMU4_Cell7_Voltage",
    "CMU4_Temp",
    "CMU5_Cell0_Voltage", "CMU5_Cell1_Voltage", "CMU5_Cell2_Voltage", "CMU5_Cell3_Voltage",
    "CMU5_Cell4_Voltage", "CMU5_Cell5_Voltage", "CMU5_Cell6_Voltage", "CMU5_Cell7_Voltage",
    "CMU5_Temp",
    "Cell1_Temp", "Cell2_Temp", "Cell3_Temp", "Cell4_Temp", "Cell5_Temp",
    "Controller_Temp_A", "Controller_Temp_B", "Controller_Temp_C", "Controller_Temp_D",
    "DSP_Board_Temp", "HeatSink_Temp",
    "Mosfet_Temp_A", "Mosfet_Temp_B", "Mosfet_Temp_C", "Mosfet_Temp_D",
    "Motor_Temp",
    "Cabin_CH4_Content", "Cabin_CO2_Content", "Cabin_CO_Content",
    "Cabin_NH3_Content", "Cabin_NO2_Content", "Cabin_O2_Content",
    "Cabin_Pressure", "Cabin_Temperature",
}

# Shared keys present in both packets
SHARED_KEYS = {"Timestamp", "_rx_time"}


def is_slow_packet(record: dict) -> bool:
    """Return True if the record is a SLOW (low-frequency) packet."""
    return bool(SLOW_ONLY_KEYS & record.keys())


def load_records(path: Path) -> list[dict]:
    records = []
    with path.open() as f:
        for lineno, line in enumerate(f, 1):
            line = line.strip()
            if not line:
                continue
            try:
                records.append(json.loads(line))
            except json.JSONDecodeError as e:
                print(f"  Warning: skipping malformed JSON on line {lineno}: {e}")
    return records


def build_csv(input_path: Path, output_path: Path) -> None:
    print(f"Reading  : {input_path}")
    records = load_records(input_path)
    print(f"  Loaded {len(records)} records")

    # Sort by receive-time so forward-fill is chronologically correct
    records.sort(key=lambda r: r.get("_rx_time", ""))

    # Discover all columns from the full file; put shared keys first
    all_keys: list[str] = []
    seen: set[str] = set()
    for r in records:
        for k in r:
            if k not in seen:
                seen.add(k)
                all_keys.append(k)

    # Reorder: shared first, then fast-only, then slow-only
    slow_keys_ordered   = [k for k in all_keys if k in SLOW_ONLY_KEYS]
    shared_keys_ordered = [k for k in all_keys if k in SHARED_KEYS]
    fast_keys_ordered   = [k for k in all_keys if k not in SLOW_ONLY_KEYS and k not in SHARED_KEYS]
    columns = shared_keys_ordered + fast_keys_ordered + slow_keys_ordered

    fast_count = slow_count = 0
    slow_state: dict = {}   # last seen values for SLOW-only fields

    with output_path.open("w", newline="") as csvfile:
        writer = csv.DictWriter(csvfile, fieldnames=columns, extrasaction="ignore")
        writer.writeheader()

        for record in records:
            if is_slow_packet(record):
                # Update the running slow state; skip writing a standalone slow row
                # (its values will appear in the next fast row via forward-fill)
                slow_state.update({k: record[k] for k in record if k in SLOW_ONLY_KEYS})
                slow_count += 1
            else:
                # FAST row: merge current fast data with last known slow values
                merged = {**slow_state, **record}
                # Fill any still-missing columns with empty string
                row = {col: merged.get(col, "") for col in columns}
                writer.writerow(row)
                fast_count += 1

    print(f"  Fast packets : {fast_count}")
    print(f"  Slow packets : {slow_count} (values forward-filled into fast rows)")
    print(f"Writing  : {output_path}")
    print(f"  Columns : {len(columns)}")
    print(f"  Rows    : {fast_count}")
    print("Done.")


if __name__ == "__main__":
    import sys

    if len(sys.argv) == 3:
        input_path  = Path(sys.argv[1])
        output_path = Path(sys.argv[2])
    elif len(sys.argv) == 2:
        input_path  = Path(sys.argv[1])
        output_path = input_path.with_suffix(".csv")
    else:
        # Default: convert the bundled example file
        input_path  = Path("telemetry_log_2026-04-18_15-03-21.jsonl")
        output_path = input_path.with_suffix(".csv")

    if not input_path.exists():
        print(f"Error: file not found: {input_path}")
        sys.exit(1)

    build_csv(input_path, output_path)