import serial
import serial.tools.list_ports
import json
import sys
from datetime import datetime, timezone

PORT = "COM6"       # change to match your Rx ESP32 port
BAUD = 115200
OUTPUT_FILE = "telemetry_log.jsonl"


def find_port():
    """Print available serial ports to help identify the right one."""
    ports = serial.tools.list_ports.comports()
    if not ports:
        print("No serial ports found.")
        return
    print("Available ports:")
    for p in ports:
        print(f"  {p.device}  —  {p.description}")


def main():
    if len(sys.argv) > 1:
        port = sys.argv[1]
    else:
        port = PORT

    find_port()
    print(f"\nConnecting to {port} at {BAUD} baud ...")

    try:
        ser = serial.Serial(port, BAUD, timeout=1)
    except serial.SerialException as e:
        print(f"Error opening port: {e}")
        sys.exit(1)

    print(f"Logging to {OUTPUT_FILE}. Press Ctrl+C to stop.\n")

    with open(OUTPUT_FILE, "a") as f:
        while True:
            try:
                raw = ser.readline()
                if not raw:
                    continue

                line = raw.decode("utf-8", errors="ignore").strip()
                if not line.startswith("{"):
                    # pass-through info/debug prints from the ESP32
                    print(f"[esp32] {line}")
                    continue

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
                ser.close()
                break


if __name__ == "__main__":
    main()
