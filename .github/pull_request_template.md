## Initial RP2350B firmware

**Before hardware testing, please read [TESTING_HANDOFF.md](https://github.com/AakritiDasgupta426/ECE362_GuitarTunas/blob/feature/breadboard-pin-map/TESTING_HANDOFF.md) for setup, current limitations, test order and logs to save for review.**

Adds a custom-board baseline with ADC FIFO/DMA capture, autocorrelation pitch estimation, MIDI tuning-file parsing, bounded pure tuning decisions, an ILI9341 meter, USB diagnostics, host tests and CI. Existing planning READMEs are preserved; see FIRMWARE.md for current behavior and limits.

## Validation

- Host tests cover six string tones with stronger second harmonics, silence, clipping, noise, frequency/cents conversion, controller stop/abort/step limits and MIDI running status/truncation/unsupported formats.
- GitHub Actions runs host sanitizers and RP2350B cross-compilation. Check the latest commit's results before review.
- No assembled-board, electrical, servo or real-guitar validation has been performed.

## Unverified assumptions / TODOs

- [ ] Confirm RP2350B crystal, flash part/capacity/boot setup and reset access.
- [ ] Confirm LCD model, power/backlight/init sequence and breadboard SPI1 routes (SCK10, MOSI11, CS9, RESET13, D/C12).
- [ ] Check SD reader SPI0 wiring (SCK2, MOSI3, MISO0, CS1); SD/FAT transport remains pending and standard tuning is the current fallback.
- [ ] Verify piezo bias/protection/filtering before enabling SENSOR_VERIFIED; validate sample rate and pitch against real recordings.
- [ ] Confirm battery divider/reference/chemistry; breadboard monitoring is disabled (-1 in CSV) until connection is confirmed.
- [ ] Calibrate servo neutral/direction/torque off instrument; implement bounded PWM bursts, independent timeout, settling and physical emergency stop before enabling motion. GPIO45 remains disconnected from PWM.
- [ ] Agree physical string/start/abort controls and MIDI format-0 six-note convention.
- [x] Implement LCD text/error screens and read-only SD target loading.
- [ ] Test actual LCD rendering, SD access and button behavior on the board.
- [ ] Confirm course peripheral objectives with TA.
- [ ] Owner installs/authorizes CodeRabbit GitHub App if wanted; YAML alone does not enable service. No app installed by this change.

Review implementation and assumptions before merging. Hardware validation and
remaining bring-up tasks continue in follow-up PRs.
