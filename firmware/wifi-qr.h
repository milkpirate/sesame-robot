#pragma once
// ======================================================================
// WiFi QR code overlay (fork-specific; see oled-compat.h for how it is hooked in)
//
// Shows a QR code for the robot's own access point in the bottom-right corner while
// the robot idles or sleeps (faces: rest, idle, idle_blink, sleepy), nothing is moving,
// the robot is not connected to a WiFi network (station mode) and no client is
// connected to its AP. In the sleeping face the "z Z z" are moved out of the QR's way. Scanning it with a phone joins the AP ("WIFI:T:WPA;S:<ssid>;P:<pass>;;").
//
// QR encoding: Nayuki's QR Code generator (PlatformIO lib "liux-pro/qrcode generator").
// The code is generated once, lazily, from AP_SSID / AP_PASS and cached.
//
// Drawn as dark modules on a light (lit) square, which is the polarity every phone
// scanner supports. Tunables (override with -D in platformio.ini or edit here):
//   WIFI_QR_SCALE   pixels per QR module (1 = smallest; use 2 if a phone can't scan it)
//   WIFI_QR_QUIET   light border around the code, in modules (spec says 4; 2 works on most)
//   WIFI_QR_MARGIN  gap between the box and the screen edge, in pixels
//   WIFI_QR_CONTRAST  panel contrast (0-255) while the code is shown. A bright panel blooms
//                   into the dark modules and the camera can't resolve them; lower = crisper.
// ======================================================================
#include <Arduino.h>
#include <qrcodegen.h>

#ifndef WIFI_QR_SCALE
#define WIFI_QR_SCALE 1
#endif
#ifndef WIFI_QR_QUIET
#define WIFI_QR_QUIET 2
#endif
#ifndef WIFI_QR_MARGIN
#define WIFI_QR_MARGIN 0
#endif
#ifndef WIFI_QR_CONTRAST
#define WIFI_QR_CONTRAST 0xFF
#endif
#define WIFI_QR_MAX_VERSION 6  // 41x41 modules, ~100+ bytes: plenty for SSID + password

namespace wifiqr {

static uint8_t code[qrcodegen_BUFFER_LEN_FOR_VERSION(WIFI_QR_MAX_VERSION)];
static uint8_t tmp[qrcodegen_BUFFER_LEN_FOR_VERSION(WIFI_QR_MAX_VERSION)];
static bool tried = false;
static bool ready = false;
static int boxPx = 0;

// WIFI: payload fields must escape \ ; , : "
inline void escapeInto(String& out, const char* s) {
  for (; *s; ++s) {
    char c = *s;
    if (c == '\\' || c == ';' || c == ',' || c == ':' || c == '"') out += '\\';
    out += c;
  }
}

inline void init(const char* ssid, const char* pass) {
  tried = true;
  String payload = "WIFI:T:";
  payload += (pass && *pass) ? "WPA" : "nopass";
  payload += ";S:";
  escapeInto(payload, ssid);
  if (pass && *pass) {
    payload += ";P:";
    escapeInto(payload, pass);
  }
  payload += ";;";

  // Smallest version that fits; spare capacity is spent on error correction for free.
  if (!qrcodegen_encodeText(payload.c_str(), tmp, code, qrcodegen_Ecc_LOW, 1,
                            WIFI_QR_MAX_VERSION, qrcodegen_Mask_AUTO, true)) {
    Serial.println(F("WiFi QR: payload too long, overlay disabled"));
    return;
  }
  int size = qrcodegen_getSize(code);
  boxPx = (size + 2 * WIFI_QR_QUIET) * WIFI_QR_SCALE;
  if (boxPx + WIFI_QR_MARGIN > SCREEN_HEIGHT) {
    Serial.printf("WiFi QR: %d px does not fit the screen, overlay disabled\n", boxPx);
    return;
  }
  Serial.printf("WiFi QR: %dx%d modules, %d px box\n", size, size, boxPx);
  ready = true;
}

inline bool faceIs(const char* name) { return currentFaceName.equalsIgnoreCase(name); }

// True while the robot is connected to a WiFi network as a station (e.g. your home network)
// or a client is connected to its own AP, i.e. the QR code isn't needed.
// Cached for 500 ms because this runs on every display refresh.
inline bool connected() {
  static unsigned long lastCheck = 0;
  static bool cached = false;
  unsigned long now = millis();
  if (lastCheck == 0 || now - lastCheck >= 500) {
    lastCheck = now;
    cached = (WiFi.status() == WL_CONNECTED) || (WiFi.softAPgetStationNum() > 0);
  }
  return cached;
}

// Idle / sleep animations only, never while a pose is running or while connected.
inline bool wanted() {
  if (currentCommand != "") return false;
  if (connected()) return false;
  return faceIs("rest") || faceIs("idle") || faceIs("idle_blink") || faceIs("sleepy");
}

// --- Sleeping face: move the "z Z z" away from the QR code ----------------------------
// In the 'rest' face (frames rest / rest-1 / rest-2 in face-bitmaps.h) the z's float to the
// right of the ")" at x 86..121, y 22..41, which is where the QR code sits. While the QR is
// shown they are moved above the face's characters, between the parentheses and below the
// scrolling header (y 0..9). Coordinates match the current art; adjust them if it changes.
#define WIFI_QR_Z_SRC_X 84  // source rectangle (only z pixels live in it; the ")" ends at x 80)
#define WIFI_QR_Z_SRC_Y 20
#define WIFI_QR_Z_W 40
#define WIFI_QR_Z_H 24
#define WIFI_QR_Z_DST_X 21  // destination of the rectangle's top-left corner
#define WIFI_QR_Z_DST_Y 10

inline void moveSleepZs(SesameOled& d) {
  uint8_t bits[(WIFI_QR_Z_W * WIFI_QR_Z_H + 7) / 8] = {0};
  for (int y = 0; y < WIFI_QR_Z_H; y++)
    for (int x = 0; x < WIFI_QR_Z_W; x++)
      if (d.getPixel(WIFI_QR_Z_SRC_X + x, WIFI_QR_Z_SRC_Y + y)) {
        int i = y * WIFI_QR_Z_W + x;
        bits[i >> 3] |= 1 << (i & 7);
      }
  d.fillRect(WIFI_QR_Z_SRC_X, WIFI_QR_Z_SRC_Y, WIFI_QR_Z_W, WIFI_QR_Z_H, SSD1306_BLACK);
  for (int y = 0; y < WIFI_QR_Z_H; y++)
    for (int x = 0; x < WIFI_QR_Z_W; x++) {
      int i = y * WIFI_QR_Z_W + x;
      if (bits[i >> 3] & (1 << (i & 7))) d.drawPixel(WIFI_QR_Z_DST_X + x, WIFI_QR_Z_DST_Y + y, SSD1306_WHITE);
    }
}

// Returns true if the code was drawn into the frame.
inline bool overlay(SesameOled& gfx) {
  if (!wanted()) return false;
  if (!tried) init(AP_SSID, AP_PASS);
  if (!ready) return false;

  const int x0 = SCREEN_WIDTH - boxPx - WIFI_QR_MARGIN;
  const int y0 = SCREEN_HEIGHT - boxPx - WIFI_QR_MARGIN;
  const int size = qrcodegen_getSize(code);

  if (faceIs("rest")) moveSleepZs(gfx);

  gfx.fillRect(x0, y0, boxPx, boxPx, SSD1306_WHITE);  // light background + quiet zone
  for (int y = 0; y < size; y++) {
    for (int x = 0; x < size; x++) {
      if (!qrcodegen_getModule(code, x, y)) continue;
      const int px = x0 + (WIFI_QR_QUIET + x) * WIFI_QR_SCALE;
      const int py = y0 + (WIFI_QR_QUIET + y) * WIFI_QR_SCALE;
      if (WIFI_QR_SCALE == 1) gfx.drawPixel(px, py, SSD1306_BLACK);
      else gfx.fillRect(px, py, WIFI_QR_SCALE, WIFI_QR_SCALE, SSD1306_BLACK);
    }
  }
  return true;
}

}  // namespace wifiqr

// Every display.display() in the sketch now draws the overlay on top of the frame first.
inline void SesameOled::display() {
  static bool lowContrast = false;
  const bool shown = wifiqr::overlay(*this);
  if (shown != lowContrast) {  // dim the panel only while the code is visible
    setContrastLevel(shown ? WIFI_QR_CONTRAST : kNormalContrast);
    lowContrast = shown;
  }
  SesameOledBase::display();
}
