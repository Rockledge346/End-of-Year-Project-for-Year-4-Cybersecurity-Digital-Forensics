import socket
import json
import csv
from pathlib import Path
from datetime import datetime, timezone

#Network Config
HOST = "0.0.0.0"
PORT = 5000

#Test Data File
CSV_FILE = Path("telemetry.csv")

FIELDS = [
        "received_utc",
        "device_id",
        "sequence_number",
        "elapsed_ms",
        "temperature_scaled"
]

def save_telemetry(data):
    """Validation and saving of one telemetry message"""

    required_fields = [
            "device_id",
            "sequence_number",
            "elapsed_ms",
            "temperature_scaled"
    ]

    if not isinstance(data, dict):
        print("Rejected: Message needs to be a JSON object")
        return

    if not all(field in data for field in required_fields):
        print("Rejected: Missing required fields")
        return

    row = {
            "received_utc": datetime.now(timezone.utc).isoformat(),
            "device_id": data["device_id"],
            "sequence_number": data["sequence_number"],
            "elapsed_ms": data["elapsed_ms"],
            "temperature_scaled": data["temperature_scaled"]
    }

    file_exists = CSV_FILE.exists()

    with CSV_FILE.open("a", newline="", encoding="utf-8") as file:
        writer = csv.DictWriter(file, fieldnames=FIELDS)

        if not file_exists or CSV_FILE.stat().st_size == 0:
            writer.writeheader()


        writer.writerow(row)

    temperature = row["temperature_scaled"] / 10

    print(
            f"Received from {row['device_id']}: "
            f"{temperature:.1f} C "
            f"(sequence {row['sequence_number']})"
    )


def main():
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as server:

        server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        server.bind((HOST, PORT))
        server.listen()

        print(f"Telemetry server listening on port {PORT}")
        print("Waiting on ESP32-S3")

        while True:
            connection, address = server.accept()

            print(f"Device connected: {address}")

            with connection:
                buffer = b""

                while True:
                    chunk = connection.recv(4096)

                    if not chunk:
                        break

                    buffer += chunk

                    while b"\n" in buffer:
                        line, buffer = buffer.split(b"\n", 1)

                        if not line.strip():
                            continue

                        try:
                            message = json.loads(line.decode("utf-8"))
                            save_telemetry(message)

                        except (json.JSONDecodeError, UnicodeDecodeError):
                            print("Rejected: Invalid JSON Message")
                        
                        except (TypeError, ValueError):
                            print("Rejected: Invalid Telemetry Value(s)")

if __name__ == "__main__":
    main()
