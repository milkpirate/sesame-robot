#pragma once
// ======================================================================
// OLED driver compatibility shim (fork-specific, keeps the main sketch untouched)
//
// The main sketch includes this file instead of <Adafruit_SSD1306.h> and keeps using
// `Adafruit_SSD1306 display(...)`, `SSD1306_WHITE`, `display.begin(SSD1306_SWITCHCAPVCC, ...)`.
// Here that name is mapped to SesameOled, which
//   * talks to either an SSD1306 (default, typically 0.96") or an SH1106
//     (typically 1.3") panel, and
//   * draws the WiFi QR overlay (wifi-qr.h) in display() on top of the current frame.
//
// Select an SH1106 panel by uncommenting the next line, or with -DOLED_SH1106 in
// platformio.ini build_flags. A wrong choice shows noise or a black screen.
// ======================================================================
//#define OLED_SH1106

#include <Adafruit_GFX.h>

#ifdef OLED_SH1106
  #include <Adafruit_SH110X.h>
  // The sketch uses the SSD1306 constant names; map them to the SH110X ones.
  #define SSD1306_WHITE SH110X_WHITE
  #define SSD1306_BLACK SH110X_BLACK
  #define SSD1306_SWITCHCAPVCC 0x02

  class SesameOledBase : public Adafruit_SH1106G {
   public:
    using Adafruit_SH1106G::Adafruit_SH1106G;
    // SSD1306-style begin(vcc, addr) -> SH1106 begin(addr, reset)
    bool begin(uint8_t /*vccMode*/, uint8_t i2cAddr) { return Adafruit_SH1106G::begin(i2cAddr, true); }
    void setContrastLevel(uint8_t level) { setContrast(level); }
    static constexpr uint8_t kNormalContrast = 0xFF;  // what Adafruit_SH1106G::begin() programs
  };
#else
  #include <Adafruit_SSD1306.h>

  class SesameOledBase : public Adafruit_SSD1306 {
   public:
    using Adafruit_SSD1306::Adafruit_SSD1306;
    void setContrastLevel(uint8_t level) {
      ssd1306_command(SSD1306_SETCONTRAST);
      ssd1306_command(level);
    }
    static constexpr uint8_t kNormalContrast = 0xCF;  // what Adafruit_SSD1306::begin() programs (128x64)
  };
#endif

class SesameOled : public SesameOledBase {
 public:
  using SesameOledBase::SesameOledBase;
  void display();  // defined in wifi-qr.h (needs the sketch's face state)
};

// From here on the sketch's `Adafruit_SSD1306 display(...)` creates a SesameOled.
#define Adafruit_SSD1306 SesameOled
