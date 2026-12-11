#pragma once
// ======================================================================
// Local (fork-specific) configuration.
//
// Included from sesame-firmware-main.ino right AFTER the upstream pin / WiFi defaults,
// so everything here overrides them without editing the upstream lines. That keeps
// merges from upstream clean. (OLED driver choice lives in oled-compat.h.)
// ======================================================================

// WiFi credentials live in include/wlan_creds.hpp (gitignored, never commit them):
//   Wlan::Client::Credentials::{SSID,Password}  home network the robot joins
//   Wlan::AP::Credentials::{SSID,Password}      access point the robot creates
#include "wlan_creds.hpp"

// --- WiFi: own access point + join the home network at the same time ---
#undef AP_SSID
#undef AP_PASS
#undef NETWORK_SSID
#undef NETWORK_PASS
#undef ENABLE_NETWORK_MODE
#define AP_SSID Wlan::AP::Credentials::SSID
#define AP_PASS Wlan::AP::Credentials::Password  // must be >= 8 characters
#define NETWORK_SSID Wlan::Client::Credentials::SSID
#define NETWORK_PASS Wlan::Client::Credentials::Password
#define ENABLE_NETWORK_MODE true

// --- Distro Board V2 (ESP32-S3) ---
#undef I2C_SDA
#undef I2C_SCL
#define I2C_SDA 8
#define I2C_SCL 9

// Servo pins for the V2 board. (The upstream servoPins array stays defined but unused:
// the macro below redirects every later use of `servoPins` to this one.)
const int localServoPins[8] = {4, 5, 6, 7, 15, 16, 17, 18};
#define servoPins localServoPins

// Servo trim (degrees). Tune with `st <motor> <value>` on the serial console, then copy
// the values printed by `st save` here.
int8_t localServoSubtrim[8] = {0, -5, -5, -10, -15, +5, -15, -5};
#define servoSubtrim localServoSubtrim

// --- WiFi QR code shown while idle / asleep (needs lib "liux-pro/qrcode generator") ---
#include "wifi-qr.h"
