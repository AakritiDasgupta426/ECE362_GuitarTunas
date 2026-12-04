#pragma once
// Team-supplied breadboard wiring; GPIO numbers, not physical package pins.
#define SERVO_PIN 45
#define PIEZO_PIN 40
#define PIEZO_CHANNEL 0
#define BATTERY_PIN 41
#define BATTERY_CHANNEL 1
// No battery connection was supplied for the breadboard.
#define BATTERY_CONNECTED 0
#define LCD_SPI_INDEX 1
#define LCD_SCK 10
#define LCD_MOSI 11
#define LCD_CS 9
#define LCD_RESET 13
#define LCD_DC 12
// Write-only LCD; no MISO pin is configured.
#define SD_SPI_INDEX 0
#define SD_CS 1
#define SD_MOSI 3
#define SD_MISO 0
#define SD_SCK 2
// Buttons must connect to ground when pressed; -1 leaves the GPIO unconfigured.
// TODO: Confirm physical controls/pins before changing any of these assignments.
#define SELECT_BUTTON_PIN -1
#define START_BUTTON_PIN -1
#define STOP_BUTTON_PIN -1
#define SAMPLE_RATE 8000
#define SAMPLE_COUNT 2048
// TODO: Confirm piezo bias, protection and anti-alias filter; 1 enables capture and servo bursts.
#define SENSOR_VERIFIED 1
// TODO: Calibrate continuous-servo neutral/direction/burst limits and emergency stop.
// Each burst is ended by a timer interrupt 300 ms after it starts.
#define SERVO_NEUTRAL_US 1500
