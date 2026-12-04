# Guitar Tunas hardware testing handoff

Read this before testing the breadboard firmware. Work through the stages below
and save the results so teammates can review them remotely. Passing CI confirms
software tests and compilation, not the assembled circuit or automatic tuning.

## What this build can do

- Display selected string/note, target and measured frequency, tuning status,
  target source and SD/sensor errors.
- Read six target notes from `TUNING.MID` on the SD card, or use clearly labeled
  standard-tuning fallback targets when startup loading fails.
- Export tuning diagnostics and requested raw sensor buffers over USB to CSV.

The current defaults deliberately limit initial bring-up:

| Feature | Current behavior |
| --- | --- |
| Piezo capture | `SENSOR_VERIFIED=1`; runs whenever monitoring is on, so confirm electrical conditioning first |
| Servo | PWM on GPIO45; 300 ms bursts while monitoring, ended by a timer interrupt; keep off the guitar until bench-tested |
| START | Resumes monitoring only; does not turn a tuning peg |
| Physical buttons | Pins are -1/unassigned; use USB commands initially |
| Battery | Sampling disabled; CSV `battery_adc=-1` means unavailable |

## Before connecting and flashing

- [ ] Confirm the actual board model, crystal, flash and BOOTSEL/reset access.
  `boards/tunas.h` currently assumes the SDK's 12 MHz crystal default, 2 MiB
  flash and W25Q080-compatible boot stage. The RP2350B chip datasheet alone does
  not confirm the external parts fitted to the board. Ask the hardware teammate
  if these assumptions cannot be checked.
- [ ] Check power, common ground, reader/display voltage compatibility and the
  breadboard wiring below. Power off before moving connections.
- [ ] Keep the servo supply disconnected and adapter off the guitar for these
  sensor/display/SD tests. This build does not provide working motor control.
- [ ] Obtain `tunas.uf2` from the latest passing Actions run on this PR branch,
  or build it following [FIRMWARE.md](FIRMWARE.md). Record the build/commit ID.
- [ ] Flash using the board's documented BOOTSEL/USB or SWD procedure. A BOOTSEL
  storage drive is different from the USB serial COM port after firmware boots.

| Device | Breadboard GPIOs |
| --- | --- |
| LCD SPI1 | CS9, RESET13, D/C12, MOSI11, SCK10; no LCD MISO |
| SD reader SPI0 | CS1, MOSI3, MISO0, SCK2 |
| Servo control | GPIO45 / PWM10 B, output disabled |
| Conditioned piezo | GPIO40 / ADC0 |

GPIO13 resets the LCD, not the RP2350. These are GPIO numbers, not package or
header pin numbers. This mapping differs from the earlier custom PCB plan.

## Test order and expected results

1. **Boot and display.** Confirm readable LCD text and a USB serial port. With
   sensor capture disabled, expect `SENSOR DISABLED`, no reliable pitch and
   `MOTOR DISABLED`. An SD error without a card is expected.
2. **Prepare targets.** Use a FAT32 SDHC card with one partition. From the repo
   root on a laptop, run `py tools/make_tuning_midi.py TUNING.MID` and copy the
   resulting file to the card root. The generator refuses to overwrite an
   existing file; reuse an existing generated file or choose a new output path.
   No sound recording is needed.
3. **Load the card.** Insert the card between loads, then send lowercase `l`
   from a USB serial terminal. Expect `SD READY` and `TARGETS: SD CACHE`.
   Select strings 6 through 1 and verify E2/A2/D3/G3/B3/E4 at approximately
   82.41/110.00/146.83/196.00/246.94/329.63 Hz.
4. **Exercise errors.** Try a card missing the file, an invalid MIDI file and a
   file over 4096 bytes. Expect an explanatory LCD message. Failed reloads keep
   the prior targets; startup failures keep `TARGETS: STANDARD`. Remove/replace
   cards only between loads. Allow a load to finish before retrying.
5. **Check the sensor electrically.** Verify piezo conditioning, bias/protection
   and safe ADC levels with appropriate measurements before enabling capture.
   Confirm `SENSOR_VERIFIED=1`, rebuild and reflash. Record that configuration
   with the commit ID. Pluck one string at a time and compare with
   a reference tuner. Save one logging session per string.
6. **Stop here for motor testing.** Servo neutral/direction/torque, bounded
   bursts, timeout and a physical abort still require implementation/calibration
   off the guitar before closed-loop tuning can be tested.

USB commands accept either case: `1`-`6` select strings, `l`/`L` reloads SD,
`s`/`S` resumes monitoring, `!` stops monitoring and `r`/`R` requests one fresh
raw sample buffer. SD loads are synchronous: display updates and command handling
pause until the current load returns. Allow it to finish before sending more commands.
`!` is not a replacement for a physical motor emergency stop.

## Save CSV logs on the laptop

The firmware runs on the board. Run these commands from the repository root in
the laptop's VS Code terminal or PowerShell, with Python 3 installed:

```powershell
py -m pip install pyserial
py -m serial.tools.list_ports -v
```

For interactive commands, one option is
`py -m serial.tools.miniterm COM5 115200 --echo`; exit with Ctrl+] afterward.
Replace COM5 with the actual board port. Close every other serial monitor before
starting the logger; only one program should own that COM port at a time.

```powershell
py tools/capture_logs.py --port COM5 --string 6 --samples --duration 60 --output logs/string6-run001
```

Repeatedly pluck the selected string during capture. Ctrl+C ends the capture
early. Use a new output directory after every reset/reflash and for every run;
existing directories are not overwritten. Change `--string` for the next string.

- `tuning_log.csv`: target/measured Hz, confidence, validity, cents error,
  capture/fault status, firmware ID and related diagnostics.
- `sensor_samples.csv`: ADC values grouped by frame ID, sample index and
  requested sample rate. A complete frame contains indices 0-2047.

With capture disabled, expect `sensor_disabled` and no raw sample rows; that is
not a failed sensor test. A stopped session reports `stopped`. A capture timeout
does not export partial/stale samples. A USB disconnect or stopping the logger
mid-transfer can leave an incomplete exported frame; retain it but note what
happened so it can be excluded from pitch analysis. USB arrival times are not
the ADC sample clock. See [LOGGING.md](LOGGING.md) for more details.

## Send back for review

Please share both CSV files and record:

- Firmware build/commit and any local configuration changes, especially capture
  enablement or button assignments. If firmware_id is unknown, supply the commit.
- Selected string, reference tuner readings and what the LCD reported.
- Photos of wiring, sensor placement and any LCD errors.
- Power setup and any resets, disconnects, timeouts or unexpected behavior.
- Which test stages passed, failed or were not attempted. Do not tick a hardware
  check solely because CI is green.

Do not assign physical buttons until the hardware teammate confirms GPIOs and
active levels. Optional button support expects active-low connections to ground
and still needs debounce/behavior testing. Additional implementation details and
remaining assumptions are in [INTEGRATION.md](INTEGRATION.md).
