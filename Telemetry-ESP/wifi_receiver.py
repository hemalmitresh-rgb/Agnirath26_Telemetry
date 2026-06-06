"""
wifi_receiver.py — Receive telemetry JSON from the AgniRath_Telemetry WiFi AP.

Setup:
    1. Connect your laptop to the "AgniRath_Telemetry" WiFi network.
    2. Run:  python wifi_receiver.py

The ESP32 AP IP is 192.168.4.1. Each JSON line is one telemetry record.
Records are appended to wifi_log.jsonl.
"""

import socket
import json
import sys
from datetime import datetime, timezone

ESP32_IP    = "192.168.4.1"
PORT        = 4210
OUTPUT_FILE = "wifi_log.jsonl"


def main():
    print(f"Connecting to {ESP32_IP}:{PORT} ...")
    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    sock.settimeout(10)
    try:
        sock.connect((ESP32_IP, PORT))
    except (socket.timeout, ConnectionRefusedError) as e:
        print(f"Connection failed: {e}")
        print("Make sure your laptop is connected to 'AgniRath_Telemetry' WiFi.")
        sys.exit(1)

    sock.settimeout(None)
    print(f"Connected. Logging to {OUTPUT_FILE}. Press Ctrl+C to stop.\n")

    with open(OUTPUT_FILE, "a") as f:
        buf = ""
        while True:
            try:
                chunk = sock.recv(4096).decode("utf-8", errors="ignore")
                if not chunk:
                    print("Connection closed by ESP32.")
                    break

                buf += chunk
                while "\n" in buf:
                    line, buf = buf.split("\n", 1)
                    line = line.strip()
                    if not line:
                        continue
                    try:
                        data = json.loads(line)
                        data["_rx_time"] = datetime.now(timezone.utc).isoformat()
                        out = json.dumps(data, separators=(",", ":"))
                        f.write(out + "\n")
                        f.flush()
                        print(out)
                    except json.JSONDecodeError:
                        print(f"[bad json] {line!r}")

            except KeyboardInterrupt:
                print("\nStopped.")
                break

    sock.close()


if __name__ == "__main__":
    main()
