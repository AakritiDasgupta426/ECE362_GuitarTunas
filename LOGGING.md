# Hardware testing and CSV logs

The firmware executes on the RP2350B, not inside VS Code. Build it and flash
the board once per firmware change. It then runs whenever the board is powered.
VS Code's terminal can run the laptop script that receives USB diagnostics;
VS Code itself is optional. The USB port must support data and be connected to
the MCU's USB interface. Confirm the custom board's boot/flash/USB wiring first.

## First setup on a Windows laptop

1. Install Python 3 and check `py --version` in the VS Code PowerShell terminal.
2. Clone/download this repository and open its root folder in VS Code.
3. Obtain the firmware from a passing GitHub Actions run, or build it using the
   Pico SDK and Arm toolchain as described in FIRMWARE.md. For local builds, add
   `-DTUNAS_BUILD_ID=<commit-id>` to CMake configuration so logs identify the code.
   CI embeds the build commit automatically. Existing builds default to `unknown`.
4. After the hardware assumptions have been verified, enter the board's documented
   BOOTSEL mode and copy `tunas.uf2` to its boot drive, or use SWD with `tunas.elf`.
   The exact button/connector sequence depends on the custom board. This has not
   been tested on the assembled PCB. A boot drive is not the USB serial port.
5. After firmware boots, identify its COM port and install the capture dependency:

```powershell
py -m pip install pyserial
py -m serial.tools.list_ports -v
```

Close any other serial monitor using that COM port before running the logger.
Replace COM5 below with the board's actual port. Run commands at repository root:

```powershell
py tools/capture_logs.py --port COM5 --string 6 --duration 60 --output logs/session-001
```

During that minute, repeatedly pluck string 6 and note what a reference tuner
reports. Ctrl+C also ends a session and closes the files. This command selects
the string for comparison; it does not arm or move the motor.

To collect raw ADC buffers as well as tuning decisions:

```powershell
py tools/capture_logs.py --port COM5 --string 6 --samples --duration 60 --output logs/session-002
```

Each output directory must be new, preventing accidental overwrite. The script
requests one raw buffer every three seconds when `--samples` is present. It does
not upload data or write to the SD card. Linux/macOS users can use `python3` and
their platform's USB serial port path instead of `py` and COM5.

## Files to send for analysis

| File | Contents |
| --- | --- |
| tuning_log.csv | Firmware ID, MCU milliseconds, frame ID, selected string, target/measured Hz, confidence, validity, cents error, battery ADC, motor/fault/capture status |
| sensor_samples.csv | Firmware ID, frame timestamp/ID, string, requested ADC sample rate, expected sample count, sample index and raw ADC value |

Both files have CSV headers. The sample file remains header-only when samples
are not requested or capture is disabled/fails. With the current default
`SENSOR_VERIFIED=0`, tuning rows report `sensor_disabled`, invalid pitch and an
empty cents error; they are not real guitar measurements. Only enable capture
after checking the sensor bias/protection/filtering electrically and rebuilding.
`timeout` means the ADC capture did not complete; that buffer is not exported.
The motor column remains `DISABLED`; no servo driver is enabled by logging.
The breadboard map leaves battery monitoring disabled (BATTERY_CONNECTED=0).
The battery_adc value -1 means unavailable, not a physical ADC measurement.

Use frame ID plus MCU timestamp to correlate both files. Index/sample-rate gives
time within a buffer; USB arrival times are not ADC sampling times. The 8000 Hz
rate is requested, not physically verified. Each complete raw frame has indices
0 through 2047; stopping/disconnecting midway may leave a partial frame, which
must be excluded from pitch analysis. Logging pauses sampling while a captured
buffer is sent, so this is not a continuous audio recording. Start a new session
directory after every board reset/reflash to avoid ambiguous frame IDs/timestamps.

Send both CSVs plus which string you plucked, reference tuner readings, power
setup, sensor placement and what appeared on the display. Note any board resets
or disconnects. Firmware ID helps reproduce results; include the commit manually
if it says `unknown`. Never treat battery_adc as a voltage/percentage until the
divider, reference and battery chemistry have been confirmed.

## Staged bring-up

1. Check power, boot, USB diagnostics and display first, with motor disconnected.
2. Verify conditioned ADC voltage; then enable sensor capture and compare each
   string with a reference tuner, collecting one session per string.
3. Test SD/FAT target loading with TUNING.MID; the LCD identifies SD CACHE versus
   STANDARD fallback targets and explains file errors. USB l retries loading.
4. Implement/calibrate bounded servo control off the guitar, including stop,
   direction, timeout and physical abort. Current firmware has no arm command.
5. Only after those checks, test small closed-loop adjustments on one string and
   confirm each movement reduces the pitch error.
