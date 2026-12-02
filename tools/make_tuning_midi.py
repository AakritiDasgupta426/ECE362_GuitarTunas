"""Generate a standard six-string tuning MIDI file, without audio recordings."""
import argparse
from pathlib import Path
import struct


def standard_tuning_midi():
    track = bytearray()
    for note in [40, 45, 50, 55, 59, 64]:
        track.extend([0, 0x90, note, 64, 96, 0x80, note, 0])
    track.extend([0, 0xff, 0x2f, 0])
    return b"MThd" + struct.pack(">IHHH", 6, 0, 1, 96) + b"MTrk" + struct.pack(">I", len(track)) + track


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path, help="New file path, for example TUNING.MID")
    args = parser.parse_args()
    with args.output.open("xb") as destination:
        destination.write(standard_tuning_midi())
    print(f"Created {args.output}; copy to the SD card root as TUNING.MID")
