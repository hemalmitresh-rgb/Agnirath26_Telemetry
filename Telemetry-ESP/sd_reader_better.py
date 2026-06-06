"""
sd_reader.py — Download session files from Reader-ESP and decode to JSONL.

Usage:
    python sd_reader.py [PORT]        e.g.  python sd_reader.py COM5

Commands at the prompt:
    list              List files on the SD card
    get <filename>    Download and decode a session file to <filename>.jsonl
    getall [start]    AUTO-DOWNLOAD files starting from session number (e.g. 'getall 140')
    del <filename>    Delete a file from the SD card
    quit              Exit
"""

import serial
import serial.tools.list_ports
import struct
import json
import sys
import os
import re  # Added for extracting numbers from filenames

PORT = "COM9"
BAUD = 115200

# ---------------------------------------------------------------------------
# CRC-16-CCITT XModem (matches pkt_crc16 in packet.h)
# ---------------------------------------------------------------------------

def crc16(data: bytes) -> int:
    crc = 0
    for b in data:
        crc ^= b << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) if (crc & 0x8000) else (crc << 1)
        crc &= 0xFFFF
    return crc

# ---------------------------------------------------------------------------
# Float16 decoder (matches f16_to_f32 in codec.h)
# ---------------------------------------------------------------------------

def f16_to_f32(h: int) -> float:
    return struct.unpack('<f', struct.pack('<e', struct.pack('<H', h)[0:2]
                                          if False else struct.pack('<H', h)))[0]

# Use Python's built-in half-float support (Python 3.6+)
def read_f16(data: bytes, offset: int) -> float:
    return struct.unpack_from('<e', data, offset)[0]

# ---------------------------------------------------------------------------
# Flag names (same order as FLAG_NAMES in downlink.cpp)
# ---------------------------------------------------------------------------

FLAG_NAMES = [
    "Precharge_Contactor_Flag1","Precharge_Contactor_Flag2","Precharge_Contactor_Flag3",
    "Precharge_Contactor_Flag4","Precharge_Contactor_Flag5","Precharge_Contactor_Flag6",
    "Precharge_Contactor_Flag7","Precharge_Contactor_Flag8",
    "Precharge_State_Flag1","Precharge_State_Flag2","Precharge_State_Flag3",
    "Precharge_State_Flag4","Precharge_State_Flag5",
    "BMS_Flag1","BMS_Flag2","BMS_Flag3","BMS_Flag4","BMS_Flag5","BMS_Flag6","BMS_Flag7",
    "BMS_Flag8","BMS_Flag9","BMS_Flag10","BMS_Flag11","BMS_Flag12","BMS_Flag13",
    "MC_Limit_Flag1","MC_Limit_Flag2","MC_Limit_Flag3","MC_Limit_Flag4",
    "MC_Limit_Flag5","MC_Limit_Flag6","MC_Limit_Flag7",
    "MC_Error_Flag1","MC_Error_Flag2","MC_Error_Flag3","MC_Error_Flag4",
    "MC_Error_Flag5","MC_Error_Flag6","MC_Error_Flag7","MC_Error_Flag8","MC_Error_Flag9",
    "MPPT_A_Flag1","MPPT_A_Flag2","MPPT_A_Flag3","MPPT_A_Flag4",
    "MPPT_A_Flag5","MPPT_A_Flag6","MPPT_A_Flag7","MPPT_A_Flag8",
    "MPPT_B_Flag1","MPPT_B_Flag2","MPPT_B_Flag3","MPPT_B_Flag4",
    "MPPT_B_Flag5","MPPT_B_Flag6","MPPT_B_Flag7","MPPT_B_Flag8",
    "MPPT_C_Flag1","MPPT_C_Flag2","MPPT_C_Flag3","MPPT_C_Flag4",
    "MPPT_C_Flag5","MPPT_C_Flag6","MPPT_C_Flag7","MPPT_C_Flag8",
    "MPPT_D_Flag1","MPPT_D_Flag2","MPPT_D_Flag3","MPPT_D_Flag4",
    "MPPT_D_Flag5","MPPT_D_Flag6","MPPT_D_Flag7","MPPT_D_Flag8",
]

# ---------------------------------------------------------------------------
# Packet decoders (mirror build_packet_A / build_packet_B in uplink.cpp)
# ---------------------------------------------------------------------------

def decode_packet_A(payload: bytes) -> dict:
    o = 0
    def rf32(name):
        nonlocal o
        v = struct.unpack_from('<f', payload, o)[0]; o += 4; return (name, v)
    def ri16(name):
        nonlocal o
        v = struct.unpack_from('<h', payload, o)[0]; o += 2; return (name, v)

    fields = [
        rf32("Timestamp"), rf32("SOC_Ah"),
        rf32("Pack_Voltage"), rf32("Pack_Current"),
        rf32("Bus_Voltage"), rf32("Bus_Current"),
        rf32("Motor_Velocity"), rf32("Vehicle_Velocity"),
        rf32("PhaseC_Current"), rf32("PhaseB_Current"),
        rf32("Input_Voltage_A"), rf32("Input_Current_A"),
        rf32("Output_Voltage_A"), rf32("Output_Current_A"),
        rf32("Input_Voltage_B"), rf32("Input_Current_B"),
        rf32("Output_Voltage_B"), rf32("Output_Current_B"),
        rf32("Input_Voltage_C"), rf32("Input_Current_C"),
        rf32("Output_Voltage_C"), rf32("Output_Current_C"),
        rf32("Input_Voltage_D"), rf32("Input_Current_D"),
        rf32("Output_Voltage_D"), rf32("Output_Current_D"),
        rf32("Latitude"), rf32("Longitude"),
        rf32("Altitude"), rf32("Speed"),
        rf32("acc_X"), rf32("acc_Y"), rf32("acc_Z"),
        rf32("Throttle_Perc"),
        ri16("Brake_Status"),
    ]
    d = dict(fields)
    # unpack 74 flags from 10 bytes
    flag_bytes = payload[o:o + 10]
    bit = 0
    for byte_val in flag_bytes:
        for b in range(8):
            if bit >= 74:
                break
            d[FLAG_NAMES[bit]] = bool((byte_val >> b) & 1)
            bit += 1
    return d


def decode_packet_B(payload: bytes) -> dict:
    o = 0
    def rf32(name):
        nonlocal o
        v = struct.unpack_from('<f', payload, o)[0]; o += 4; return (name, v)
    def rf16(name):
        nonlocal o
        v = struct.unpack_from('<e', payload, o)[0]; o += 2; return (name, v)
    def ri16(name):
        nonlocal o
        v = struct.unpack_from('<h', payload, o)[0]; o += 2; return (name, v)
    def ri32(name):
        nonlocal o
        v = struct.unpack_from('<i', payload, o)[0]; o += 4; return (name, v)

    cell_names = [
        f"CMU{cmu}_Cell{cell}_Voltage"
        for cmu in range(1, 6) for cell in range(8)
    ]

    fields = [
        rf32("Timestamp"),
        rf16("CMU1_Temp"), rf16("Cell1_Temp"),
        rf16("CMU2_Temp"), rf16("Cell2_Temp"),
        rf16("CMU3_Temp"), rf16("Cell3_Temp"),
        rf16("CMU4_Temp"), rf16("Cell4_Temp"),
        rf16("CMU5_Temp"), rf16("Cell5_Temp"),
        rf16("Motor_Temp"), rf16("HeatSink_Temp"), rf16("DSP_Board_Temp"),
        rf16("Mosfet_Temp_A"), rf16("Controller_Temp_A"),
        rf16("Mosfet_Temp_B"), rf16("Controller_Temp_B"),
        rf16("Mosfet_Temp_C"), rf16("Controller_Temp_C"),
        rf16("Mosfet_Temp_D"), rf16("Controller_Temp_D"),
        *[rf16(n) for n in cell_names],
        ri16("Cabin_CO_Content"), ri16("Cabin_CH4_Content"),
        ri16("Cabin_NH3_Content"), ri16("Cabin_NO2_Content"),
        ri16("Cabin_O2_Content"), ri16("Cabin_Temperature"),
        ri32("Cabin_Pressure"),
        ri16("Cabin_CO2_Content"),
    ]
    return dict(fields)

# ---------------------------------------------------------------------------
# Binary file decoder
# ---------------------------------------------------------------------------

HEADER = bytes([0xDE, 0xAD, 0xBE, 0xEF])

def decode_binary(data: bytes) -> list[dict]:
    records = []
    i = 0
    while i < len(data) - 9:
        idx = data.find(HEADER, i)
        if idx == -1:
            break
        i = idx + 4
        if i + 5 > len(data):
            break

        pay_len  = struct.unpack_from('<H', data, i)[0];     i += 2
        exp_crc  = struct.unpack_from('<H', data, i)[0];     i += 2
        pkt_type = data[i];                                  i += 1

        if pay_len > 200 or i + pay_len > len(data):
            continue

        payload = data[i:i + pay_len]
        i += pay_len

        actual_crc = crc16(bytes([pkt_type]) + payload)
        if actual_crc != exp_crc:
            print(f"  [warn] CRC mismatch at offset {idx} (got {actual_crc:#06x}, want {exp_crc:#06x})")
            continue

        try:
            if pkt_type == ord('A'):
                records.append(decode_packet_A(payload))
            elif pkt_type == ord('B'):
                records.append(decode_packet_B(payload))
            else:
                print(f"  [warn] unknown packet type {pkt_type:#04x}")
        except struct.error as e:
            print(f"  [warn] decode error: {e}")

    return records

# ---------------------------------------------------------------------------
# Serial helpers
# ---------------------------------------------------------------------------

def read_line(ser: serial.Serial, timeout: float = 5.0) -> str:
    ser.timeout = timeout
    line = ser.readline()
    return line.decode("utf-8", errors="ignore").strip()

# ---------------------------------------------------------------------------
# Commands
# ---------------------------------------------------------------------------

def do_list(ser: serial.Serial):
    ser.write(b"LIST\n")
    while True:
        line = read_line(ser)
        if line == "END":
            break
        parts = line.split()
        if not parts or parts[0].startswith("[") or len(parts) < 2:
            continue
        print(" ", line)

def do_get(ser: serial.Serial, filename: str, threshold: float = 0.0):
    ser.write(f"GET {filename}\n".encode())
    response = read_line(ser)
    if response.startswith("ERR"):
        print(f"Error: {response}")
        return

    if not response.startswith("SIZE "):
        print(f"Unexpected response: {response}")
        return

    size = int(response.split()[1])
    print(f"  Downloading {size} bytes...")

    data = b""
    ser.timeout = 10.0
    while len(data) < size:
        chunk = ser.read(size - len(data))
        if not chunk:
            print("  Timeout waiting for data")
            break
        data += chunk

    print(f"  Received {len(data)} bytes")

    # decode
    records = decode_binary(data)
    
    # --- VELOCITY FILTERING LOGIC ---
    max_vel = 0.0
    for r in records:
        if "Vehicle_Velocity" in r:
            if r["Vehicle_Velocity"] > max_vel:
                max_vel = r["Vehicle_Velocity"]
                
    if max_vel < threshold:
        print(f"  [SKIPPED] {filename} max speed was {max_vel:.2f}. Not saving.")
        return # Exit the function before saving any files!
    # --------------------------------

    print(f"  [SAVING] Max velocity {max_vel:.2f}. Decoded {len(records)} packets")

    out_path = os.path.splitext(filename)[0] + ".jsonl"
    with open(out_path, "w") as f:
        for r in records:
            f.write(json.dumps(r, separators=(",", ":")) + "\n")
    print(f"  Saved to {out_path}")

    # also save raw binary
    raw_path = filename if not filename.startswith("/") else filename[1:]
    with open(raw_path, "wb") as f:
        f.write(data)
    print(f"  Raw binary saved to {raw_path}")


def do_get_all_moving(ser: serial.Serial, threshold: float = 20.0, start_num: int = 0):
    print(f"\nFetching list of all files to filter (Speed > {threshold}, Starting at Session >= {start_num})...")
    ser.write(b"LIST\n")
    files_to_download = []
    
    while True:
        line = read_line(ser)
        if line == "END":
            break
        parts = line.split()
        if not parts or parts[0].startswith("[") or len(parts) < 2:
            continue
        
        filename = parts[0]
        if filename.endswith(".bin"):
            # Extract the number from the filename using regex
            match = re.search(r'\d+', filename)
            if match:
                file_num = int(match.group())
                if file_num >= start_num:
                    files_to_download.append(filename)
            else:
                # If there's no number in the filename, just include it to be safe
                if start_num == 0:
                    files_to_download.append(filename)

    # Sort files by their embedded number if possible so they download in order
    def extract_num(f_name):
        m = re.search(r'\d+', f_name)
        return int(m.group()) if m else 0

    files_to_download.sort(key=extract_num)

    print(f"Found {len(files_to_download)} files matching criteria. Starting batch download...\n")
    for f in files_to_download:
        print(f"--- Processing {f} ---")
        # Call do_get, but pass the threshold
        do_get(ser, f, threshold=threshold)
        print("") # Blank line for readability

def do_del(ser: serial.Serial, filename: str):
    ser.write(f"DEL {filename}\n".encode())
    print(" ", read_line(ser))

# ---------------------------------------------------------------------------
# Main
# ---------------------------------------------------------------------------

def main():
    port = sys.argv[1] if len(sys.argv) > 1 else PORT

    print("Available ports:")
    for p in serial.tools.list_ports.comports():
        print(f"  {p.device}  —  {p.description}")

    print(f"\nConnecting to {port} at {BAUD}...")
    try:
        ser = serial.Serial(port, BAUD, timeout=5)
    except serial.SerialException as e:
        print(f"Error: {e}"); sys.exit(1)

    # print startup messages (shows "SD ready" or "SD init failed")
    import time; time.sleep(1.5)
    startup = ser.read_all().decode("utf-8", errors="ignore").strip()
    if startup:
        print("ESP32:", startup)
    print("Connected. Type 'help' for commands.\n")

    while True:
        try:
            cmd = input("sd> ").strip()
        except (EOFError, KeyboardInterrupt):
            print("\nBye."); break

        if not cmd:
            continue
        elif cmd == "help":
            print("  list              List files on SD card")
            print("  get <filename>    Download and decode file to JSONL")
            print("  getall [start]    AUTO-DOWNLOAD files starting from session number (e.g. 'getall 140')")
            print("  del <filename>    Delete file from SD card")
            print("  quit              Exit")
        elif cmd == "list":
            do_list(ser)
        elif cmd.startswith("getall"):
            parts = cmd.split()
            start_val = 0
            thresh_val = 20.0
            
            # If the user typed a start number like "getall 140"
            if len(parts) >= 2:
                try:
                    start_val = int(parts[1])
                except ValueError:
                    print("Invalid start number. Using 0.")
                    
            # If the user typed a start number and a custom speed like "getall 140 30"
            if len(parts) >= 3:
                try:
                    thresh_val = float(parts[2])
                except ValueError:
                    print("Invalid threshold. Using 20.0")

            do_get_all_moving(ser, threshold=thresh_val, start_num=start_val)
            
        elif cmd.startswith("get "):
            # threshold=0 means if you manually ask for a specific file, it always downloads it
            do_get(ser, cmd[4:].strip(), threshold=0.0)
        elif cmd.startswith("del "):
            do_del(ser, cmd[4:].strip())
        elif cmd in ("quit", "exit", "q"):
            break
        else:
            print("Unknown command. Type 'help'.")

    ser.close()

if __name__ == "__main__":
    main()