# Test Mode Guide

Quick component testing without the complexity.

## Build Test Firmware

```bash
export PICO_SDK_PATH=/path/to/pico-sdk
cmake -S . -B build-rp2350 -DTUNAS_FIRMWARE=ON -DPICO_NO_PICOTOOL=OFF
cmake --build build-rp2350
```

This creates two binaries:
- **`build-rp2350/tunas.uf2`** — Production firmware (full tuning loop)
- **`build-rp2350/tunas_test.uf2`** — Test firmware (component testing)

## Flash Test Firmware

1. Hold BOOTSEL, plug into USB
2. Drag `tunas_test.uf2` to the USB drive
3. Open serial terminal (115200 baud)
4. You'll see:
```
=== GUITAR TUNAS TEST MODE ===
Commands:
  t - Test ADC (pluck string)
  s - Servo test (CW/CCW/STOP)
  l - LCD test (draw patterns)
  d - SD card test (load MIDI)
  f - Full integration test
  h - Show this help
```

## Testing Each Component

### ADC/Piezo Test (`t`)
1. Send: `t`
2. Firmware says: "Pluck the string and press any key to capture..."
3. Pluck the string
4. Press enter
5. **Expected output:**
   ```
   ✓ PITCH DETECTED
     Frequency: 329.63 Hz
     Confidence: 0.950 (need >= 0.85)
     Closest MIDI note: 64
   ```

**If it fails:**
- "No valid pitch detected" → Check piezo is connected, signal is strong, ADC voltage is 0-3.3V
- "Confidence too low" → Piezo may need re-biasing or conditioning

---

### Servo Test (`s`)
1. Send: `s`
2. Firmware cycles: STOP → TIGHTEN → LOOSEN → STOP (each 500ms)
3. **What to check with multimeter/oscilloscope on GPIO 45:**
   - Should see ~50 Hz square wave (20 ms period)
   - Pulse width should be:
     - STOP: 1500 µs
     - TIGHTEN: 1300 µs
     - LOOSEN: 1700 µs
   - Should return to 1500 µs (STOP) after each command

**If servo doesn't respond:**
- Check GPIO 45 wiring
- Verify PWM power supply (servo ground must be connected to RP2350 ground)
- Check servo is a continuous-rotation servo (not standard servo)

---

### LCD Test (`l`)
1. Send: `l`
2. Screen should display:
   ```
   LCD TEST
   String: 1 (E4)
   Target: 329.63 Hz
   Measured: ---
   Status: TEST
   ```

**Check:**
- Text is visible
- Colors are correct
- Brightness is adequate
- No artifacts or dead pixels

**If blank/no display:**
- Check SPI1 wiring (GPIO 10, 11, 9, 12, 13)
- Verify LCD power supply
- Check LCD reset pin is working (GPIO 13 should pulse on startup)

---

### SD Card Test (`d`)
1. Send: `d`
2. Should show:
   ```
   ✓ SD card loaded! Target notes:
     String 6 (E2): MIDI 40 = 82.41 Hz
     String 5 (A2): MIDI 45 = 110.00 Hz
     ...
   ```

**If fails with errors:**
- "SD NOT DETECTED" → Check SPI0 wiring (GPIO 2,3,0,1) and power
- "FILE NOT FOUND" → Copy `TUNING.MID` to SD card root
- "INVALID MIDI" → Regenerate MIDI file (must have exactly 6 note-on events)

---

### Full Integration Test (`f`)
1. Send: `f`
2. Interactive mode:
   - `p` - Pluck and measure pitch
   - `t` - Tighten servo (300ms)
   - `l` - Loosen servo (300ms)
   - `x` - Exit

**Example flow:**
```
p                           # Pluck string
  Measured: 329.50 Hz
  Target: 329.63 Hz
  Error: -0.4 cents [IN TUNE]

t                           # Adjust servo
  Servo: TIGHTEN (300ms)...
  Done

p                           # Measure again
  Measured: 330.10 Hz
  Target: 329.63 Hz
  Error: 2.4 cents [SHARP]

l                           # Adjust opposite direction
  Servo: LOOSEN (300ms)...
  Done
```

---

## Testing Checklist

After each component test passes, mark it:

- [ ] **ADC**: Can detect pitch within ±2 Hz of reference tuner
- [ ] **Servo**: Pulses 50 Hz, responds to CW/CCW/STOP commands
- [ ] **LCD**: Text and graphics display correctly
- [ ] **SD**: Loads TUNING.MID with correct target notes
- [ ] **Full Loop**: Pluck → measure → adjust → reach in-tune

---

## Switching Back to Production Firmware

Once all tests pass, and the fault-path, motor-stop, session-reset and
maximum-total-movement checks have also passed (keep the servo off the guitar
until they do):

1. Confirm `board_config.h`:
   ```c
   #define SENSOR_VERIFIED 1    // Enable automatic tuning
   ```

2. Build production firmware:
   ```bash
   cmake --build build-rp2350
   ```

3. Flash `tunas.uf2` (not tunas_test.uf2)

4. Do not attach the servo to the guitar until every safety check above has
   passed. The device then tunes automatically when you:
   - Select a string (1-6 on serial)
   - Pluck it
   - Let the servo adjust until "IN TUNE"

---

## Quick Troubleshooting

| Problem | Test | Fix |
|---------|------|-----|
| No pitch detected | `t` (ADC) | Check piezo connections, signal level, ADC voltage range |
| Servo doesn't move | `s` (Servo) | Verify GPIO 45 wiring, power, ground connection |
| LCD blank | `l` (LCD) | Check SPI1 wiring, power, reset pin |
| SD card error | `d` (SD) | Check SPI0 wiring, copy TUNING.MID to SD root |
| Servo moves wrong direction | `f` (Full) | Swap SERVO_TIGHTEN_US and SERVO_LOOSEN_US in servo.c |
| Confidence too low | `t` (ADC) | Pluck harder, check piezo bias voltage, verify 0-3.3V range |

