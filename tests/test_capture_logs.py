import csv
import importlib.util
from pathlib import Path
import tempfile
import unittest

SPEC = importlib.util.spec_from_file_location("capture_logs", Path(__file__).resolve().parents[1] / "tools" / "capture_logs.py")
logs = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(logs)


class FakeSerial:
    def __init__(self, *args, **kwargs):
        self.commands = []
        self.lines = iter([
            b"boot message\n",
            b"D,abc123,100,1,6,82.407,0.000,0.0000,0,,1234,DISABLED,0,sensor_disabled\n",
            b"R,abc123,200,2,6,8000,2048,0,2048\n",
            b"R,abc123,200,2,6,8000,2048,1,",
            b"2049\n",
            b"R,incomplete\n",
        ])

    def __enter__(self):
        return self

    def __exit__(self, *args):
        return False

    def write(self, data):
        self.commands.append(data)

    def readline(self, maximum):
        try:
            return next(self.lines)
        except StopIteration:
            raise KeyboardInterrupt


class CaptureTests(unittest.TestCase):
    def test_split_records_and_preserve_empty_error(self):
        with tempfile.TemporaryDirectory() as temporary:
            output = Path(temporary) / "session"
            device = FakeSerial()
            counts = logs.capture("COM5", output, 60, 6, True, lambda *args, **kwargs: device)
            self.assertEqual(counts, {"D": 1, "R": 2})
            self.assertEqual(device.commands[:2], [b"6", b"r"])
            with (output / "tuning_log.csv").open(newline="") as source:
                rows = list(csv.DictReader(source))
            self.assertEqual(rows[0]["cents_error"], "")
            self.assertEqual(rows[0]["capture_status"], "sensor_disabled")
            with (output / "sensor_samples.csv").open(newline="") as source:
                rows = list(csv.DictReader(source))
            self.assertEqual([row["sample_index"] for row in rows], ["0", "1"])
            self.assertEqual(rows[0]["requested_sample_rate_hz"], "8000")
            with self.assertRaises(FileExistsError):
                logs.capture("COM5", output, 60, 6, False, FakeSerial)

    def test_ignores_unrecognized_and_partial_records(self):
        for line in ["", "booting", "D,partial", "R,partial"]:
            self.assertIsNone(logs.parse_record(line))


if __name__ == "__main__":
    unittest.main()
