# SD targets, status screens and controls

For the team testing the hardware, start with [TESTING_HANDOFF.md](TESTING_HANDOFF.md).

## Implemented in this branch

- Latest breadboard pins: LCD SPI1 GPIO9-13, SD SPI0 GPIO0-3,
  servo GPIO45 and conditioned piezo ADC0/GPIO40.
- SPI SD/FAT adapter loads `0:/TUNING.MID` at startup, and USB command `l`
  retries loading after card insertion/replacement. Files are opened read-only;
  the file and filesystem are closed/unmounted after each load. Do not swap
  cards while a load is in progress. No card-detect GPIO was supplied.
  Each explicit load marks the medium uninitialized before mounting, so card
  replacement between loads does not reuse the previous card's cached state.
  Loads are synchronous; UI/command processing waits for the driver to return.
- The whole file is limited to 4096 bytes. Missing card/filesystem, missing file,
  I/O/short-read/close errors, oversized files and invalid MIDI have distinct LCD
  messages. Targets change only after the entire operation succeeds. Startup
  failure leaves standard tuning; failed reload keeps the last successful SD
  targets. The screen explicitly labels STANDARD versus SD CACHE.
- The supported MIDI convention remains format 0, one PPQN track, exactly six
  positive-velocity note-ons in string 6-to-1 order (MIDI notes 36-76), and final
  end-of-track. This is a target list, not a MIDI player.
- LCD text includes selected string/note/octave, target and measured Hz,
  FLAT/SHARP/IN TUNE with cents, sensor disabled/timeout/no reliable signal,
  target source, SD status and stopped/monitoring state. The existing meter stays.
- USB `1`-`6` selects string, `s` starts/resumes monitoring, `!` stops monitoring
  and `r` requests raw samples. Uppercase `S`, `L` and `R` are also accepted.
  Starting monitoring never arms a servo.
- Optional active-low physical NEXT/START/STOP buttons use pull-ups and GPIO
  falling-edge interrupts with a 50 ms repeat guard. STOP wins simultaneous
  physical START/STOP. Assignments default to -1, so no unconfirmed pins are
  configured. Buttons affect monitoring, not motor power. No emergency-stop
  implementation for an enabled motor is claimed. Wiring, press/release behavior
  and debounce still require hardware testing.

## SD preparation and tests

Use an SDHC card with a FAT32 filesystem and one partition for initial bring-up.
The chosen library does not support older SDSC cards. Copy a qualifying file as
`TUNING.MID` at the card root (not inside a directory). No formatting or writes
are performed by this application. Verify reader voltage compatibility, pull-ups
and common ground before connection. Transfers use a conservative 1 MHz SPI rate.

Generate the standard-tuning file on the laptop with
`py tools/make_tuning_midi.py TUNING.MID`, then copy it to the card root. The
generator refuses to overwrite an existing file. It requires no audio recording
and no third-party Python modules.

Firmware builds fetch the RP2350-compatible
[no-OS-FatFS-SD-SDIO-SPI-RPi-Pico library](https://github.com/carlk3/no-OS-FatFS-SD-SDIO-SPI-RPi-Pico)
at a fixed commit in CMakeLists.txt. This requires Git/network on first build.
Its Apache-2.0 license, bundled FatFs license and other upstream notices remain
in the dependency source. The CI artifact includes the dependency source archive
so licenses/notices accompany distributed firmware. Host tests do not fetch it.

The host storage test replaces FatFs and SD hardware calls with fakes, testing
success, cleanup and unchanged targets on each failure. It does not demonstrate
actual card access or the upstream filesystem implementation. UI tests verify
the status strings/target source and pitch states, not LCD electrical behavior.
Firmware CI compiles against the actual dependency and checks ELF/UF2 output.

Hardware SD test checklist:

1. Boot without a card: LCD reports an SD mount/init error and STANDARD targets.
2. Insert a card missing the file; press `l`: LCD reports missing TUNING.MID.
3. Try invalid/oversized files: LCD reports the error and keeps prior targets.
4. Load a valid alternate tuning: LCD target notes/Hz match the file for all six
   selected strings, and source reads SD CACHE.
5. Remove/replace the card only between loads, then press `l` to test recovery.

## Still awaiting hardware information

Knowing RP2350B confirms the package/pin family but not the external crystal or
flash actually fitted to a board. The board header currently assumes the SDK's
12 MHz crystal default, 2 MiB flash, and W25Q080-compatible boot stage. Do not mark
these verified from a generic chip datasheet. Confirm board model/schematic or
component markings before flashing, then check BOOTSEL/USB/SWD/reset access.

Physical buttons are not finalized: the team must provide free GPIOs, ground
connection/active level and desired behavior. Do not select pins used by LCD,
SD, ADC, servo, USB, crystal, flash or existing board peripherals. Update
SELECT_BUTTON_PIN/START_BUTTON_PIN/STOP_BUTTON_PIN only after that review.

Sensor capture remains gated by SENSOR_VERIFIED=0, battery reads remain disabled,
and servo output remains disconnected. Validate piezo conditioning, supply and
servo stop/direction/limits before their respective hardware tests. Real SD,
LCD and button tests remain unchecked until run on the board.
