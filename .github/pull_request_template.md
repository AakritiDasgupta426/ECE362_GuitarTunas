## Initial RP2350B firmware

Adds a custom-board baseline with ADC FIFO/DMA capture, autocorrelation pitch estimation, MIDI tuning-file parsing, bounded pure tuning decisions, an ILI9341 meter, USB diagnostics, host tests and CI. Existing planning READMEs are preserved; see FIRMWARE.md for current behavior and limits.

## Validation

- Host tests cover six string tones with stronger second harmonics, silence, clipping, noise, frequency/cents conversion, controller stop/abort/step limits and MIDI running status/truncation/unsupported formats.
- GitHub Actions runs host sanitizers and RP2350B cross-compilation. Check the latest commit's results before review.
- No assembled-board, electrical, servo or real-guitar validation has been performed.

## Unverified assumptions / TODOs

- [ ] Confirm RP2350B crystal, flash part/capacity/boot setup and reset access.
- [ ] Confirm LCD model, power/backlight/init sequence and SPI0 GPIO2-7 routes.
- [ ] Confirm display SD slot SPI1 GPIO8-11 exact roles; SD/FAT transport remains pending and standard tuning is the current fallback.
- [ ] Verify piezo bias/protection/filtering before enabling SENSOR_VERIFIED; validate sample rate and pitch against real recordings.
- [ ] Confirm battery divider/reference/chemistry; raw ADC only for now.
- [ ] Calibrate servo neutral/direction/torque off instrument; implement bounded PWM bursts, independent timeout, settling and physical emergency stop before enabling motion. GPIO0 remains disconnected from PWM.
- [ ] Agree physical string/start/abort controls and MIDI format-0 six-note convention.
- [ ] Complete LCD text/error screens and integrated SD target selection.
- [ ] Confirm course peripheral objectives with TA.
- [ ] Owner installs/authorizes CodeRabbit GitHub App if wanted; YAML alone does not enable service. No app installed by this change.

Keep as draft during bring-up; do not merge until teammate review.
