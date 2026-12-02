# Initial RP2350B firmware

See [INTEGRATION.md](INTEGRATION.md) for SD file loading, LCD text/error screens,
optional button configuration, third-party dependency and current test boundaries.

Both original READMEs are preserved as historical planning documents. This file
describes the latest RP2350B breadboard wiring. Firmware has not been validated
on hardware.
The repository review found only main, with README.md and README (1).md at
41fea2a7b55c078bca6288d59cc373a8a8bf9695; no existing firmware or instructions.

## Pin map

| Function | GPIO / peripheral |
| --- | --- |
| Servo | 45 / PWM10 B, disconnected from PWM in this revision |
| Conditioned piezo | 40 / ADC0 |
| Battery divider | Not supplied for breadboard; disabled (reserved GPIO41 / ADC1) |
| LCD | SPI1 SCK=10, MOSI=11, CS=9, RESET=13, D/C=12; write-only, no MISO |
| SD reader | SPI0 SCK=2, MOSI=3, MISO=0, CS=1; read-only TUNING.MID loading |

This build targets the team's latest breadboard map, replacing the earlier PCB
map. Do not flash it onto the earlier PCB wiring (servo GPIO0, LCD SPI0 GPIO2-7,
SD SPI1 GPIO8-11). GPIO0 is now reserved for SD MISO. GPIO13 resets the LCD,
not the MCU. LCD MISO is unnecessary because the driver only writes commands/pixels.

These are GPIO numbers, not physical package pin numbers. RP2350B ADC0/1
are GPIO40/41; using an RP2350A/Pico 2 board definition would be incorrect.
See the [SDK hardware documentation](https://www.raspberrypi.com/documentation/pico-sdk/hardware.html).

## Build and test

Host prerequisites: CMake, C11 compiler, math library. From the repository root:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

Firmware prerequisites: Arm GNU toolchain, CMake, Pico SDK 2.2.0 with submodules.

```sh
export PICO_SDK_PATH=/absolute/path/to/pico-sdk
cmake -S . -B build-rp2350 -DTUNAS_FIRMWARE=ON -DPICO_NO_PICOTOOL=OFF
cmake --build build-rp2350
```

The SDK fetches/builds picotool when needed, requiring network access and a host
C/C++ compiler. Picotool is enabled to generate UF2 output; CI explicitly checks
that both tunas.uf2 and tunas.elf exist and are nonempty before uploading.
Do not flash before the board header's flash/crystal/boot assumptions are checked.
After verification, use the board's documented BOOTSEL/USB or SWD procedure for
tunas.uf2/tunas.elf. Reset-button wiring and boot access remain team TODOs.
CI runs host tests with address/undefined sanitizers and cross-compiles the
RP2350B target. Neither passing job demonstrates electrical or tuning behavior.

## Current behavior and boundaries

- USB serial accepts 6 through 1 for low E through high E; ! stops monitoring,
  s resumes monitoring and l reloads SD targets. No command arms the motor.
  Defaults to low E. Tagged CSV records include target/measured Hz, confidence,
  signal validity, cents error, raw battery and capture/fault status. The `r`
  command requests the next fresh ADC buffer. See [LOGGING.md](LOGGING.md) for
  laptop capture commands and separate tuning/raw-sample CSV files.
- Sensor capture is gated by SENSOR_VERIFIED=0. Confirm conditioning before
  enabling it. Hardware-paced 8 kHz ADC FIFO/DMA collects 2048 samples, with a
  500 ms capture timeout. Battery reads happen only after capture stops.
- Normalized autocorrelation subtracts DC and compares interpolated period
  peaks in 65-400 Hz. It selects the earliest strong peak within 0.005 of the
  best peak height, rejecting early harmonic peaks while preferring the shortest
  matching period for pure tones. Silence, ADC rail clipping and low confidence
  are rejected. Ten-times-stronger second harmonics are in synthetic tests; real recordings,
  octave ambiguity, transients and timing accuracy still need validation.
- Pure controller uses +/-5 cents, a 200-cent error gate and at most 20 decisions
  per session. Invalid armed readings/abort latch a fault. These provisional
  values require validation. No motor commands are sent: GPIO45 stays an input.
  There is no runtime arm command. Servo pulse width alone cannot guarantee stop.
- ILI9341 driver provides a portrait RGB565 meter plus text with target/measured
  pitch, cents/status, SD file errors, target source and monitoring state.
  Missing signal leaves only center. Electrical initialization remains provisional.
- MIDI parser accepts SMF format 0, one PPQN track, exactly six positive-velocity
  note-on events (MIDI 36-76), in string 6-to-1 order; ignores timing and note-off,
  skips bounded meta/SysEx payloads, supports channel running status, requires
  final end-of-track. Output is unchanged on errors. Format 1/2 and SMPTE are
  rejected. This is a tuning-file convention, not a general MIDI player.
- SD/FAT reading now attempts TUNING.MID at boot or USB l. Startup failure keeps
  built-in standard tuning; failed reload keeps the prior targets. The LCD labels
  the target source and error. File size is capped at 4096 bytes; hardware card
  access still needs testing. See INTEGRATION.md for file format and dependencies.

## Teammate review and bring-up checklist

- [ ] Verify RP2350B package, crystal frequency, flash part/capacity and boot setup.
- [ ] Check LCD part number, SPI mode, supply, reset, gamma/power sequence,
      orientation, backlight power/control and supplied SPI1/control routes.
- [ ] Check SD reader SPI0 RX/CS/SCK/TX wiring, voltage and pull-ups.
- [ ] Validate piezo bias/protection/anti-aliasing and safe ADC levels before capture.
- [ ] Confirm battery connection/divider/reference/chemistry. BATTERY_CONNECTED=0
      skips battery ADC initialization/reads and logs -1 (unavailable), not a voltage.
- [ ] Validate ADC sample timing and pitch against a reference on all strings.
- [ ] Confirm servo model, supply/common ground, neutral, direction, torque and
      coupling off the guitar first; implement bounded 50 Hz bursts with a timeout
      independent of UI/ADC, settling and fresh readings, and physical emergency stop.
- [ ] Choose physical string-select/start/abort inputs; the reset button is not
      assigned an invented GPIO. USB serial is a bring-up aid only.
- [x] Implement SD/FAT target loading and LCD text/errors with host tests.
- [ ] Validate actual SD access, LCD rendering and optional buttons on hardware.
- [ ] Verify all fault paths, motor stop, session reset and maximum total movement
      before allowing automatic tuning on a guitar. Keep motor disabled until then.
- [ ] Confirm course approval for two SPI objectives with TA.

## CodeRabbit

C/C++ changes can be reviewed through CodeRabbit's GitHub pull-request integration.
The repository owner must install/authorize the [GitHub App](https://github.com/apps/coderabbitai)
for this repository; adding YAML does not install it. No app was installed here.
The included configuration requests draft reviews. See
[review configuration](https://docs.coderabbit.ai/reference/configuration) and
[trigger troubleshooting](https://kb.coderabbit.ai/articles/1442026547-troubleshoot-why-coderabbit-reviews-might-not-trigger).
After installation, use `@coderabbitai review` if an automatic review does not start.
Check applicable plan/public-repository limits in the owner's account. Treat AI
feedback as supplementary to teammate and electrical review.
