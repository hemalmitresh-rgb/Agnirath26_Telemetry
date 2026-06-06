"""
PostProcess.py
-----------
Full telemetry PostProcess:
  1. Tabulate  – convert JSONL log(s) into a single merged CSV
  2. Clean     – drop zero-velocity rows, NaNs, and apply velocity/power filters
  3. Plot      – generate and save all analysis figures

Usage
-----
  python3 PostProcess.py run1.jsonl [run2.jsonl ...]          # multiple JSONL files
  python3 PostProcess.py run1.jsonl --out my_run              # custom output folder name
"""

import os
import sys
import json
import csv
import struct
import argparse
from pathlib import Path

import numpy as np
import pandas as pd
import matplotlib.pyplot as plt
from sklearn.cluster import KMeans


# =============================================================================
# STEP 1 – TABULATE
# Convert one or more JSONL telemetry logs → merged DataFrame
# =============================================================================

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

SHARED_KEYS = {"Timestamp", "_rx_time"}


def _is_slow_packet(record: dict) -> bool:
    return bool(SLOW_ONLY_KEYS & record.keys())


def _load_jsonl(path: Path) -> list[dict]:
    records = []
    with path.open() as f:
        for lineno, line in enumerate(f, 1):
            line = line.strip()
            if not line:
                continue
            try:
                records.append(json.loads(line))
            except json.JSONDecodeError as e:
                print(f"  Warning: skipping malformed JSON on line {lineno} of {path.name}: {e}")
    return records


def tabulate(jsonl_paths: list[Path]) -> pd.DataFrame:
    """Load and merge one or more JSONL files into a single DataFrame."""
    all_records = []
    for p in jsonl_paths:
        print(f"  Reading {p.name} …")
        all_records.extend(_load_jsonl(p))
    print(f"  Total records loaded: {len(all_records)}")

    # Sort chronologically
    all_records.sort(key=lambda r: r.get("_rx_time", ""))

    # Discover column order
    all_keys, seen = [], set()
    for r in all_records:
        for k in r:
            if k not in seen:
                seen.add(k)
                all_keys.append(k)

    slow_keys   = [k for k in all_keys if k in SLOW_ONLY_KEYS]
    shared_keys = [k for k in all_keys if k in SHARED_KEYS]
    fast_keys   = [k for k in all_keys if k not in SLOW_ONLY_KEYS and k not in SHARED_KEYS]
    columns     = shared_keys + fast_keys + slow_keys

    rows = []
    slow_state: dict = {}
    fast_count = slow_count = 0

    for record in all_records:
        if _is_slow_packet(record):
            slow_state.update({k: record[k] for k in record if k in SLOW_ONLY_KEYS})
            slow_count += 1
        else:
            merged = {**slow_state, **record}
            rows.append({col: merged.get(col, None) for col in columns})
            fast_count += 1

    print(f"  Fast packets: {fast_count}  |  Slow packets (forward-filled): {slow_count}")
    return pd.DataFrame(rows, columns=columns)


# =============================================================================
# STEP 2 – CLEAN
# =============================================================================

def _fix_soc_float(val):
    """Fix SOC_Ah values stored as raw bytes instead of float."""
    if pd.isna(val):
        return val
    if val > 1e6:
        try:
            return struct.unpack('f', struct.pack('I', int(val)))[0]
        except Exception:
            return val
    return val


def clean(df: pd.DataFrame) -> pd.DataFrame:
    """Drop zero-velocity rows, NaNs, derive time/power columns, apply filters."""

    # Fix SOC encoding artefact
    df['SOC_Ah'] = df['SOC_Ah'].apply(_fix_soc_float)

    # Time columns
    df['_rx_time'] = pd.to_datetime(df['_rx_time'], format='ISO8601')
    # Localize to UTC if timezone-naive, then convert to Asia/Kolkata
    if df['_rx_time'].dt.tz is None:
        df['_rx_time'] = df['_rx_time'].dt.tz_localize('UTC')
    df['_rx_time'] = df['_rx_time'].dt.tz_convert('Asia/Kolkata')
    df['_time_sec'] = (df['_rx_time'].dt.hour * 3600
                       + df['_rx_time'].dt.minute * 60
                       + df['_rx_time'].dt.second
                       + df['_rx_time'].dt.microsecond / 1e6)
    df['_time_str'] = df['_rx_time'].dt.strftime('%H:%M:%S')

    # Convert velocity to km/h
    df['Vehicle_Velocity'] = df['Vehicle_Velocity'] * 3.6

    # Derived power columns
    df['Power_consumed']   = df['Bus_Voltage'] * df['Bus_Current']
    df['Total_Input_Power'] = (df['Input_Current_A'] * df['Input_Voltage_A']
                              + df['Input_Current_B'] * df['Input_Voltage_B']
                              + df['Input_Current_C'] * df['Input_Voltage_C']
                              + df['Input_Current_D'] * df['Input_Voltage_D'])
    df['Output_Power']     = df['Power_consumed']

    # Battery
    df['Pack_Voltage_V']   = df['Pack_Voltage'] / 1000.0
    df['Battery_Level_Pct'] = ((df['SOC_Ah'] * df['Pack_Voltage']) / 3055.0) * 100

    # Acceleration
    df['Time_diff']    = df['_rx_time'].diff().dt.total_seconds()
    df['Acceleration'] = df['Vehicle_Velocity'].diff() / df['Time_diff']
    
    
    df = df[
        ((df['Vehicle_Velocity'] >= 0.1) & (df['Power_consumed'] > 0.1)) |
        (df['Power_consumed'] < -0.1)
    ].copy()   
    df.reset_index(drop=True, inplace=True)
    # Outlier filter
    # df = df[(df['Vehicle_Velocity'] < 80)
    #         & (df['Power_consumed'] < 3000)
    #         & (df['Vehicle_Velocity'] > 0)].copy()
    # df = df[(np.abs(df['Vehicle_Velocity']) > 0.5)].copy()
    
    # Drop NaNs after all derived columns are created
    # df.dropna()
    # df.reset_index(drop=True)

    print(f"  Rows after cleaning: {len(df)}")
    return df


# =============================================================================
# STEP 3 – PLOTS
# =============================================================================

MPPT_MAPPING = [('A', '1'), ('B', '2'), ('C', '3'), ('D', '4')]


def _save_fig(output_folder: str, name: str):
    plt.tight_layout()
    fig_path = os.path.join(output_folder, f"{name}.png")
    plt.savefig(fig_path, dpi=200)
    print(f"  Saved: {fig_path}")
    plt.close()


def _time_ticks(df: pd.DataFrame, n: int = 8):
    if len(df) == 0:
        return [], []
    idx  = np.linspace(0, len(df) - 1, n, dtype=int)
    secs = df['_time_sec'].iloc[idx].values
    lbls = df['_time_str'].iloc[idx].values
    return secs, lbls


def generate_plots(df: pd.DataFrame, output_folder: str):
    if len(df) == 0:
        print("  WARNING: No data to plot (all rows removed during cleaning)")
        return
    df_low_accel = df[df['Acceleration'].abs() < 0.05].copy()
    df_low_accel['Vehicle_Velocity_kmph'] = df_low_accel['Vehicle_Velocity']

    # ------------------------------------------------------------------
    # Plot 1: Vehicle Velocity vs Power Consumed
    # ------------------------------------------------------------------
    plt.figure(figsize=(8, 5))
    plt.scatter(df['Vehicle_Velocity'], df['Power_consumed'], alpha=0.5)
    plt.xlabel('Vehicle Velocity (km/h)')
    plt.ylabel('Power Consumed (W)')
    plt.title('Vehicle Velocity vs Power Consumed')
    plt.grid(True, linestyle='--', alpha=0.6)
    _save_fig(output_folder, 'Vehicle Velocity vs Power Consumed')

    # ------------------------------------------------------------------
    # Plot 2: CMU Temperature vs Time
    # ------------------------------------------------------------------
    plt.figure(figsize=(10, 6))
    plt.scatter(df['_time_sec'], df['CMU1_Temp'], alpha=0.5, label='CMU1', color='blue')
    plt.scatter(df['_time_sec'], df['CMU2_Temp'], alpha=0.5, label='CMU2', color='red')
    plt.xticks(*_time_ticks(df), rotation=45)
    plt.xlabel('Time of Day (HH:MM:SS)')
    plt.ylabel('CMU Temperature (°C)')
    plt.title('CMU Temperature vs Time')
    plt.legend()
    plt.grid()
    _save_fig(output_folder, 'CMU Temperature vs Time')

    # ------------------------------------------------------------------
    # Plot 3: Vehicle Velocity vs Output Power (Low Acceleration)
    # ------------------------------------------------------------------
    target_velocities_kmph = [30, 40, 50, 60]
    range_kmph = 5

    plt.figure(figsize=(10, 6))
    plt.scatter(df_low_accel['Vehicle_Velocity_kmph'], df_low_accel['Output_Power'],
                alpha=0.5, color='orange', label='Data Points')

    for i, target in enumerate(target_velocities_kmph):
        mask   = ((df_low_accel['Vehicle_Velocity_kmph'] >= target - range_kmph) &
                  (df_low_accel['Vehicle_Velocity_kmph'] <= target + range_kmph))
        subset = df_low_accel[mask]
        if not subset.empty:
            avg_power = subset['Output_Power'].mean()
            plt.scatter(target, avg_power, color='red', s=200, marker='o',
                        edgecolor='black', zorder=5,
                        label='Avg within ±5 km/h' if i == 0 else "")
            plt.annotate(
                f'Target: {target} km/h\nAvg: {avg_power:.0f} W\n(±5 km/h)',
                (target, avg_power), textcoords="offset points", xytext=(0, 15),
                ha='center', bbox=dict(boxstyle="round,pad=0.3", fc="white",
                                       ec="black", lw=1, alpha=0.8),
                fontweight='bold', zorder=6)

    plt.xlabel('Vehicle Velocity (km/h)')
    plt.ylabel('Output Power (W)')
    plt.title('Vehicle Velocity vs Output Power (Low Acceleration)')
    plt.legend()
    plt.grid(True, linestyle='--', alpha=0.6)
    _save_fig(output_folder, 'Vehicle Velocity vs Output Power (Low Acceleration)')

    # ------------------------------------------------------------------
    # Plot 4: Input Power (Solar) vs Time  – first 800 rows
    # ------------------------------------------------------------------
    df1 = df.iloc[:800]
    plt.figure(figsize=(10, 5))
    plt.scatter(df1['_time_sec'], df1['Total_Input_Power'], color='green', s=10, alpha=0.5)
    plt.xticks(*_time_ticks(df1), rotation=45)
    plt.xlabel('Time of Day (HH:MM:SS)')
    plt.ylabel('Total Solar Input Power (W)')
    plt.title('Input Power (Solar) vs Time')
    plt.grid(True, linestyle='--', alpha=0.6)
    _save_fig(output_folder, 'Input Power (Solar) vs Time')

    # ------------------------------------------------------------------
    # Plot 5: Input Power vs Mosfet Temps with Cluster Timestamps
    # ------------------------------------------------------------------
    plt.figure(figsize=(12, 8))

    def _plot_and_cluster(temp_col, marker, color, label):
        valid = df[[temp_col, 'Total_Input_Power', '_rx_time']].dropna()
        if len(valid) < 3:
            return
        kmeans = KMeans(n_clusters=3, random_state=42, n_init=10)
        X = valid[[temp_col, 'Total_Input_Power']].values
        valid = valid.copy()
        valid['cluster'] = kmeans.fit_predict(X)
        plt.scatter(valid[temp_col], valid['Total_Input_Power'],
                    label=label, alpha=0.3, marker=marker, color=color)
        for cluster_id in range(3):
            c_data = valid[valid['cluster'] == cluster_id]
            if c_data.empty:
                continue
            cx = c_data[temp_col].mean()
            cy = c_data['Total_Input_Power'].mean()
            avg_ts = pd.to_datetime(c_data['_rx_time'].astype('int64').mean())
            time_str = avg_ts.strftime('%H:%M:%S')
            plt.scatter(cx, cy, color='black', s=80, edgecolor='white', zorder=5)
            plt.annotate(time_str, (cx, cy), xytext=(5, 5),
                         textcoords='offset points',
                         bbox=dict(boxstyle="round,pad=0.2", fc="white",
                                   ec="black", lw=1, alpha=0.8),
                         fontsize=8, fontweight='bold', zorder=6)

    _plot_and_cluster('Mosfet_Temp_A', 'o', 'blue',   'MPPT A Mosfet')
    _plot_and_cluster('Mosfet_Temp_B', 'x', 'red',    'MPPT B Mosfet')
    _plot_and_cluster('Mosfet_Temp_C', '^', 'green',  'MPPT C Mosfet')
    _plot_and_cluster('Mosfet_Temp_D', 's', 'purple', 'MPPT D Mosfet')

    plt.xlabel('Mosfet Temperature (°C)')
    plt.ylabel('Total Input Power (W)')
    plt.title('Total Input Power vs Mosfet Temps (with Cluster Avg Timestamps)')
    plt.legend()
    plt.grid(True, linestyle='--', alpha=0.6)
    _save_fig(output_folder, 'Total Input Power vs Mosfet Temps (with Cluster Avg Timestamps)')

    # ------------------------------------------------------------------
    # Plot 6: Each MPPT Power Input vs Time of Day
    # ------------------------------------------------------------------
    plt.figure(figsize=(10, 6))
    for letter, num in MPPT_MAPPING:
        power = df[f'Input_Voltage_{letter}'] * df[f'Input_Current_{letter}']
        plt.scatter(df['_time_sec'], power, label=f'MPPT {num}', s=10, alpha=0.5)
    plt.xticks(*_time_ticks(df), rotation=45)
    plt.xlabel('Time of Day (HH:MM:SS)')
    plt.ylabel('MPPT Input Power (W)')
    plt.title('Each MPPT Power Input vs Time of Day')
    plt.legend()
    plt.grid(True, linestyle='--', alpha=0.6)
    _save_fig(output_folder, 'Each MPPT Power Input vs Time of Day')

    # ------------------------------------------------------------------
    # Plot 7: Each MPPT Power vs Its Own Mosfet Temp (2×2 grid)
    # ------------------------------------------------------------------
    fig, axs = plt.subplots(2, 2, figsize=(14, 10))
    axs = axs.flatten()
    for i, (letter, num) in enumerate(MPPT_MAPPING):
        power    = df[f'Input_Voltage_{letter}'] * df[f'Input_Current_{letter}']
        temp_col = f'Mosfet_Temp_{letter}'
        axs[i].scatter(df[temp_col], power, alpha=0.5, color='darkblue')
        axs[i].set_xlabel(f'Mosfet Temperature {letter} (°C)')
        axs[i].set_ylabel(f'MPPT {num} Power (W)')
        axs[i].set_title(f'MPPT {num} Power Input vs Mosfet Temp {letter}')
        axs[i].grid(True, linestyle='--', alpha=0.6)
    plt.tight_layout()
    _save_fig(output_folder, 'Each MPPT Power Input vs Its Own Mosfet Temp')

    # ------------------------------------------------------------------
    # Plot 8: Battery Level vs Time
    # ------------------------------------------------------------------
    plt.figure(figsize=(10, 5))
    plt.scatter(df['_time_sec'], df['Battery_Level_Pct'], color='purple', s=10, alpha=0.5)
    plt.xticks(*_time_ticks(df), rotation=45)
    plt.xlabel('Time of Day (HH:MM:SS)')
    plt.ylabel('Battery Level (%)')
    plt.title('Battery Level vs Time (%)')
    plt.grid(True, linestyle='--', alpha=0.6)
    _save_fig(output_folder, 'Battery Level vs Time')


# =============================================================================
# ENTRY POINT
# =============================================================================

def main():
    parser = argparse.ArgumentParser(description="Telemetry pipeline: tabulate → clean → plot")
    parser.add_argument('inputs', nargs='+', help='One or more .jsonl input files')
    parser.add_argument('--out', default=None,
                        help='Output folder name (default: stem of first input file)')
    args = parser.parse_args()

    jsonl_paths = [Path(p) for p in args.inputs]
    for p in jsonl_paths:
        if not p.exists():
            print(f"Error: file not found: {p}")
            sys.exit(1)

    output_folder = args.out or Path(args.inputs[0]).stem
    os.makedirs(output_folder, exist_ok=True)
    print(f"\nOutput folder: {output_folder}/")

    # ── 1. Tabulate ──────────────────────────────────────────────────
    print("\n[1/3] Tabulating …")
    df = tabulate(jsonl_paths)

    # ── 2. Clean ─────────────────────────────────────────────────────
    print("\n[2/3] Cleaning …")
    df = clean(df)

    # Save cleaned CSV inside the output folder
    csv_path = os.path.join(output_folder, f"{output_folder}_cleaned.csv")
    df.to_csv(csv_path, index=False)
    print(f"  Saved cleaned CSV: {csv_path}")

    # ── 3. Plot ──────────────────────────────────────────────────────
    print("\n[3/3] Generating plots …")
    generate_plots(df, output_folder)

    print(f"\nDone. All outputs written to: {output_folder}/")


if __name__ == "__main__":
    main()