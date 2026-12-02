"""Save USB diagnostics as separate tuning and raw-sample CSV files."""

import argparse
import csv
from pathlib import Path
import time


TUNING_HEADER = [
    "firmware_id", "mcu_ms", "frame_id", "string", "target_hz", "measured_hz",
    "confidence", "valid", "cents_error", "battery_adc", "motor", "fault",
    "capture_status",
]
SAMPLE_HEADER = [
    "firmware_id", "mcu_ms", "frame_id", "string", "requested_sample_rate_hz",
    "samples_in_frame", "sample_index", "adc_raw",
]


def parse_record(line):
    fields = next(csv.reader([line.strip()]))
    if not fields:
        return None
    header = {"D": TUNING_HEADER, "R": SAMPLE_HEADER}.get(fields[0])
    if header is None or len(fields) != len(header) + 1:
        return None
    return fields[0], fields[1:]


def capture(port, output, duration, string, samples, serial_factory):
    output.mkdir(parents=True, exist_ok=False)
    counts = {"D": 0, "R": 0}
    with (output / "tuning_log.csv").open("w", newline="", encoding="utf-8") as tuning:
        with (output / "sensor_samples.csv").open("w", newline="", encoding="utf-8") as raw:
            writers = {"D": csv.writer(tuning), "R": csv.writer(raw)}
            writers["D"].writerow(TUNING_HEADER)
            writers["R"].writerow(SAMPLE_HEADER)
            with serial_factory(port, 115200, timeout=0.25, write_timeout=1) as device:
                device.write(str(string).encode("ascii"))
                deadline = time.monotonic() + duration
                next_samples = 0
                pending = b""
                try:
                    while time.monotonic() < deadline:
                        if samples and time.monotonic() >= next_samples:
                            device.write(b"r")
                            next_samples = time.monotonic() + 3
                        pending += device.readline(4096)
                        if not pending.endswith(b"\n"):
                            continue
                        line = pending.decode("ascii", errors="replace")
                        pending = b""
                        record = parse_record(line)
                        if record is None:
                            continue
                        kind, fields = record
                        writers[kind].writerow(fields)
                        counts[kind] += 1
                        if kind == "D":
                            tuning.flush()
                        else:
                            raw.flush()
                except KeyboardInterrupt:
                    pass
    return counts


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", required=True, help="USB serial port, for example COM5")
    parser.add_argument("--output", type=Path, required=True, help="New directory; existing directories are never overwritten")
    parser.add_argument("--duration", type=float, default=60, help="Capture seconds (default 60)")
    parser.add_argument("--string", type=int, choices=range(1, 7), default=6)
    parser.add_argument("--samples", action="store_true", help="Request a fresh ADC buffer every three seconds")
    args = parser.parse_args()
    if not 0 < args.duration < 86400:
        parser.error("--duration must be between 0 and 86400 seconds")
    try:
        import serial
    except ImportError:
        parser.error("Install pyserial first: py -m pip install pyserial")
    try:
        counts = capture(args.port, args.output, args.duration, args.string, args.samples, serial.Serial)
    except (OSError, serial.SerialException) as error:
        parser.exit(1, f"Capture failed: {error}\nAny partial logs remain in {args.output}\n")
    print(f"Saved {counts['D']} tuning rows and {counts['R']} sample rows in {args.output}")
    if not counts["D"]:
        print("No tuning records received. Check the port, firmware and USB connection.")
    if args.samples and not counts["R"]:
        print("No raw samples received. Check capture_status; sensor capture may still be disabled.")


if __name__ == "__main__":
    main()
