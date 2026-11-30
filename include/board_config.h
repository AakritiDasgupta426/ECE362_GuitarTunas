#pragma once
#define SERVO_PIN 0
#define PIEZO_PIN 40
#define PIEZO_CHANNEL 0
#define BATTERY_PIN 41
#define BATTERY_CHANNEL 1
#define LCD_SCK 2
#define LCD_MOSI 3
#define LCD_MISO 4
#define LCD_CS 5
#define LCD_RESET 6
#define LCD_DC 7
// TODO: Confirm display SD socket SPI1 RX=8, CS=9, SCK=10, TX=11.
// No SD GPIOs are initialized until the schematic confirms those roles.
#define SAMPLE_RATE 8000
#define SAMPLE_COUNT 2048
// TODO: Enable only after checking piezo bias, protection and anti-alias filter.
#define SENSOR_VERIFIED 0
// TODO: Calibrate continuous-servo neutral/direction/burst limits and emergency stop.
// Firmware deliberately never arms the motor in this initial revision.
#define SERVO_NEUTRAL_US 1500
