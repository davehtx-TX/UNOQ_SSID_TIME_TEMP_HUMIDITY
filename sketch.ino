
#include <SPI.h>
#include <Arduino_RouterBridge.h>

#define TFT_CS   10
#define TFT_DC    8
#define TFT_RST   9
#define TFT_BL    7
#define DHT_PIN   3

#define ILI_SWRESET  0x01
#define ILI_SLPOUT   0x11
#define ILI_DISPON   0x29
#define ILI_CASET    0x2A
#define ILI_PASET    0x2B
#define ILI_RAMWR    0x2C
#define ILI_MADCTL   0x36
#define ILI_COLMOD   0x3A
#define ILI_FRMCTR1  0xB1
#define ILI_DFUNCTR  0xB6
#define ILI_PWCTR1   0xC0
#define ILI_PWCTR2   0xC1
#define ILI_VMCTR1   0xC5
#define ILI_VMCTR2   0xC7
#define ILI_GMCTRP1  0xE0
#define ILI_GMCTRN1  0xE1

#define SPI_SPEED 1000000

#define BLACK   0x0000
#define WHITE   0xFFFF
#define RED     0xF800
#define GREEN   0x07E0
#define BLUE    0x001F
#define YELLOW  0xFFE0
#define CYAN    0x07FF
#define ORANGE  0xFD20
#define MAGENTA 0xF81F

// ── SPI helpers ────────────────────────────────────────────────────────────

void tft_cmd(uint8_t c) {
  SPI.beginTransaction(SPISettings(SPI_SPEED, MSBFIRST, SPI_MODE0));
  digitalWrite(TFT_DC, LOW);
  digitalWrite(TFT_CS, LOW);
  SPI.transfer(c);
  digitalWrite(TFT_CS, HIGH);
  SPI.endTransaction();
}

void tft_data8(uint8_t d) {
  SPI.beginTransaction(SPISettings(SPI_SPEED, MSBFIRST, SPI_MODE0));
  digitalWrite(TFT_DC, HIGH);
  digitalWrite(TFT_CS, LOW);
  SPI.transfer(d);
  digitalWrite(TFT_CS, HIGH);
  SPI.endTransaction();
}

void tft_init() {
  pinMode(TFT_CS,  OUTPUT); digitalWrite(TFT_CS,  HIGH);
  pinMode(TFT_DC,  OUTPUT); digitalWrite(TFT_DC,  HIGH);
  pinMode(TFT_RST, OUTPUT);
  pinMode(TFT_BL,  OUTPUT); digitalWrite(TFT_BL,  HIGH);

  digitalWrite(TFT_RST, HIGH); delay(10);
  digitalWrite(TFT_RST, LOW);  delay(10);
  digitalWrite(TFT_RST, HIGH); delay(120);

  SPI.begin();

  tft_cmd(ILI_SWRESET); delay(150);
  tft_cmd(ILI_SLPOUT);  delay(50);
  tft_cmd(ILI_PWCTR1);  tft_data8(0x23);
  tft_cmd(ILI_PWCTR2);  tft_data8(0x10);
  tft_cmd(ILI_VMCTR1);  tft_data8(0x3E); tft_data8(0x28);
  tft_cmd(ILI_VMCTR2);  tft_data8(0x86);
  tft_cmd(ILI_MADCTL);  tft_data8(0x28);
  tft_cmd(ILI_COLMOD);  tft_data8(0x55);
  tft_cmd(ILI_FRMCTR1); tft_data8(0x00); tft_data8(0x18);
  tft_cmd(ILI_DFUNCTR); tft_data8(0x08); tft_data8(0x82); tft_data8(0x27);
  tft_cmd(ILI_GMCTRP1);
  tft_data8(0x0F); tft_data8(0x31); tft_data8(0x2B); tft_data8(0x0C);
  tft_data8(0x0E); tft_data8(0x08); tft_data8(0x4E); tft_data8(0xF1);
  tft_data8(0x37); tft_data8(0x07); tft_data8(0x10); tft_data8(0x03);
  tft_data8(0x0E); tft_data8(0x09); tft_data8(0x00);
  tft_cmd(ILI_GMCTRN1);
  tft_data8(0x00); tft_data8(0x0E); tft_data8(0x14); tft_data8(0x03);
  tft_data8(0x11); tft_data8(0x07); tft_data8(0x31); tft_data8(0xC1);
  tft_data8(0x48); tft_data8(0x08); tft_data8(0x0F); tft_data8(0x0C);
  tft_data8(0x31); tft_data8(0x36); tft_data8(0x0F);
  tft_cmd(ILI_DISPON);
  delay(100);
}

void tft_setWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
  tft_cmd(ILI_CASET);
  SPI.beginTransaction(SPISettings(SPI_SPEED, MSBFIRST, SPI_MODE0));
  digitalWrite(TFT_DC, HIGH); digitalWrite(TFT_CS, LOW);
  SPI.transfer(x0 >> 8); SPI.transfer(x0 & 0xFF);
  SPI.transfer(x1 >> 8); SPI.transfer(x1 & 0xFF);
  digitalWrite(TFT_CS, HIGH); SPI.endTransaction();

  tft_cmd(ILI_PASET);
  SPI.beginTransaction(SPISettings(SPI_SPEED, MSBFIRST, SPI_MODE0));
  digitalWrite(TFT_DC, HIGH); digitalWrite(TFT_CS, LOW);
  SPI.transfer(y0 >> 8); SPI.transfer(y0 & 0xFF);
  SPI.transfer(y1 >> 8); SPI.transfer(y1 & 0xFF);
  digitalWrite(TFT_CS, HIGH); SPI.endTransaction();

  tft_cmd(ILI_RAMWR);
}

void tft_fillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color) {
  tft_setWindow(x, y, x + w - 1, y + h - 1);
  uint8_t hi = color >> 8, lo = color & 0xFF;
  static uint8_t buf[320 * 2];
  SPI.beginTransaction(SPISettings(SPI_SPEED, MSBFIRST, SPI_MODE0));
  digitalWrite(TFT_DC, HIGH); digitalWrite(TFT_CS, LOW);
  for (uint16_t row = 0; row < h; row++) {
    for (uint16_t i = 0; i < w && i < 320; i++) {
      buf[i * 2] = hi; buf[i * 2 + 1] = lo;
    }
    SPI.transfer(buf, w * 2);
  }
  digitalWrite(TFT_CS, HIGH); SPI.endTransaction();
}

void tft_fillScreen(uint16_t color) {
  tft_fillRect(0, 0, 320, 240, color);
}

// ── 5x7 font ──────────────────────────────────────────────────────────────

static const uint8_t FONT[27][8] = {
  {0b01110,0b10001,0b10001,0b11111,0b10001,0b10001,0b10001,0b00000}, // A
  {0b11110,0b10001,0b10001,0b11110,0b10001,0b10001,0b11110,0b00000}, // B
  {0b01110,0b10001,0b10000,0b10000,0b10000,0b10001,0b01110,0b00000}, // C
  {0b11110,0b10001,0b10001,0b10001,0b10001,0b10001,0b11110,0b00000}, // D
  {0b11111,0b10000,0b10000,0b11110,0b10000,0b10000,0b11111,0b00000}, // E
  {0b11111,0b10000,0b10000,0b11110,0b10000,0b10000,0b10000,0b00000}, // F
  {0b01110,0b10001,0b10000,0b10111,0b10001,0b10001,0b01110,0b00000}, // G
  {0b10001,0b10001,0b10001,0b11111,0b10001,0b10001,0b10001,0b00000}, // H
  {0b01110,0b00100,0b00100,0b00100,0b00100,0b00100,0b01110,0b00000}, // I
  {0b00111,0b00010,0b00010,0b00010,0b10010,0b10010,0b01100,0b00000}, // J
  {0b10001,0b10010,0b10100,0b11000,0b10100,0b10010,0b10001,0b00000}, // K
  {0b10000,0b10000,0b10000,0b10000,0b10000,0b10000,0b11111,0b00000}, // L
  {0b10001,0b11011,0b10101,0b10101,0b10001,0b10001,0b10001,0b00000}, // M
  {0b10001,0b11001,0b10101,0b10011,0b10001,0b10001,0b10001,0b00000}, // N
  {0b01110,0b10001,0b10001,0b10001,0b10001,0b10001,0b01110,0b00000}, // O
  {0b11110,0b10001,0b10001,0b11110,0b10000,0b10000,0b10000,0b00000}, // P
  {0b01110,0b10001,0b10001,0b10001,0b10101,0b10010,0b01101,0b00000}, // Q
  {0b11110,0b10001,0b10001,0b11110,0b10100,0b10010,0b10001,0b00000}, // R
  {0b01111,0b10000,0b10000,0b01110,0b00001,0b00001,0b11110,0b00000}, // S
  {0b11111,0b00100,0b00100,0b00100,0b00100,0b00100,0b00100,0b00000}, // T
  {0b10001,0b10001,0b10001,0b10001,0b10001,0b10001,0b01110,0b00000}, // U
  {0b10001,0b10001,0b10001,0b10001,0b10001,0b01010,0b00100,0b00000}, // V
  {0b10001,0b10001,0b10001,0b10101,0b10101,0b11011,0b10001,0b00000}, // W
  {0b10001,0b10001,0b01010,0b00100,0b01010,0b10001,0b10001,0b00000}, // X
  {0b10001,0b10001,0b01010,0b00100,0b00100,0b00100,0b00100,0b00000}, // Y
  {0b11111,0b00001,0b00010,0b00100,0b01000,0b10000,0b11111,0b00000}, // Z
  {0b00000,0b00000,0b00000,0b00000,0b00000,0b00000,0b00000,0b00000}, // space
};

static const uint8_t DIGITS[10][8] = {
  {0b01110,0b10001,0b10011,0b10101,0b11001,0b10001,0b01110,0b00000}, // 0
  {0b00100,0b01100,0b00100,0b00100,0b00100,0b00100,0b01110,0b00000}, // 1
  {0b01110,0b10001,0b00001,0b00110,0b01000,0b10000,0b11111,0b00000}, // 2
  {0b11111,0b00010,0b00100,0b00010,0b00001,0b10001,0b01110,0b00000}, // 3
  {0b00010,0b00110,0b01010,0b10010,0b11111,0b00010,0b00010,0b00000}, // 4
  {0b11111,0b10000,0b11110,0b00001,0b00001,0b10001,0b01110,0b00000}, // 5
  {0b01110,0b10000,0b10000,0b11110,0b10001,0b10001,0b01110,0b00000}, // 6
  {0b11111,0b00001,0b00010,0b00100,0b01000,0b01000,0b01000,0b00000}, // 7
  {0b01110,0b10001,0b10001,0b01110,0b10001,0b10001,0b01110,0b00000}, // 8
  {0b01110,0b10001,0b10001,0b01111,0b00001,0b00001,0b01110,0b00000}, // 9
};

static const uint8_t SYMBOLS[6][8] = {
  {0b00000,0b00000,0b00000,0b00000,0b00000,0b01100,0b01100,0b00000}, // . [0]
  {0b00000,0b01100,0b01100,0b00000,0b01100,0b01100,0b00000,0b00000}, // : [1]
  {0b00000,0b00000,0b00000,0b11111,0b00000,0b00000,0b00000,0b00000}, // - [2]
  {0b00001,0b00010,0b00100,0b01000,0b10000,0b00000,0b00000,0b00000}, // / [3]
  {0b00110,0b01001,0b01001,0b00110,0b00000,0b00000,0b00000,0b00000}, // ^ = ° [4]
  {0b11000,0b11001,0b00010,0b00100,0b01000,0b10011,0b00011,0b00000}, // % [5]
};

void tft_drawGlyph(uint16_t x, uint16_t y, const uint8_t glyph[8],
                   uint16_t fg, uint16_t bg, uint8_t scale) {
  for (uint8_t row = 0; row < 7; row++) {
    for (uint8_t col = 0; col < 5; col++) {
      uint16_t color = (glyph[row] & (1 << (4 - col))) ? fg : bg;
      tft_fillRect(x + col * scale, y + row * scale, scale, scale, color);
    }
  }
}

void tft_drawChar(uint16_t x, uint16_t y, char c,
                  uint16_t fg, uint16_t bg, uint8_t scale) {
  if      (c >= '0' && c <= '9') tft_drawGlyph(x, y, DIGITS[c-'0'], fg, bg, scale);
  else if (c == '.')              tft_drawGlyph(x, y, SYMBOLS[0],    fg, bg, scale);
  else if (c == ':')              tft_drawGlyph(x, y, SYMBOLS[1],    fg, bg, scale);
  else if (c == '-')              tft_drawGlyph(x, y, SYMBOLS[2],    fg, bg, scale);
  else if (c == '/')              tft_drawGlyph(x, y, SYMBOLS[3],    fg, bg, scale);
  else if (c == '^')              tft_drawGlyph(x, y, SYMBOLS[4],    fg, bg, scale);
  else if (c == '%')              tft_drawGlyph(x, y, SYMBOLS[5],    fg, bg, scale);
  else if (c >= 'A' && c <= 'Z') tft_drawGlyph(x, y, FONT[c-'A'],   fg, bg, scale);
  else if (c >= 'a' && c <= 'z') tft_drawGlyph(x, y, FONT[c-'a'],   fg, bg, scale);
  else                            tft_drawGlyph(x, y, FONT[26],      fg, bg, scale);
}

void tft_drawText(uint16_t x, uint16_t y, const char* text,
                  uint16_t fg, uint16_t bg, uint8_t scale) {
  uint16_t cx = x;
  for (int i = 0; text[i] != '\0'; i++) {
    tft_drawChar(cx, y, text[i], fg, bg, scale);
    cx += (5 + 1) * scale;
  }
}

void tft_clearRow(uint16_t y, uint16_t h) {
  tft_fillRect(0, y, 320, h, BLACK);
}

// ── DHT22 bit-bang ─────────────────────────────────────────────────────────

bool dht_read(float &temp, float &hum) {
  uint8_t data[5] = {0};

  pinMode(DHT_PIN, OUTPUT);
  digitalWrite(DHT_PIN, LOW);
  delay(18);
  digitalWrite(DHT_PIN, HIGH);
  delayMicroseconds(40);
  pinMode(DHT_PIN, INPUT_PULLUP);

  uint32_t timeout = micros();
  while (digitalRead(DHT_PIN) == HIGH) {
    if (micros() - timeout > 100) return false;
  }
  timeout = micros();
  while (digitalRead(DHT_PIN) == LOW) {
    if (micros() - timeout > 100) return false;
  }
  timeout = micros();
  while (digitalRead(DHT_PIN) == HIGH) {
    if (micros() - timeout > 100) return false;
  }

  for (int i = 0; i < 40; i++) {
    timeout = micros();
    while (digitalRead(DHT_PIN) == LOW) {
      if (micros() - timeout > 100) return false;
    }
    delayMicroseconds(35);
    if (digitalRead(DHT_PIN) == HIGH) {
      data[i / 8] |= (1 << (7 - (i % 8)));
    }
    timeout = micros();
    while (digitalRead(DHT_PIN) == HIGH) {
      if (micros() - timeout > 100) return false;
    }
  }

  if (data[4] != ((data[0] + data[1] + data[2] + data[3]) & 0xFF))
    return false;

  hum  = ((data[0] << 8) | data[1]) * 0.1f;
  temp = (((data[2] & 0x7F) << 8) | data[3]) * 0.1f;
  if (data[2] & 0x80) temp = -temp;
  return true;
}

// ── State ──────────────────────────────────────────────────────────────────

String g_ssid        = "Waiting...";
String g_ip          = "";
String g_date        = "";
String g_time        = "";
float  g_temp        = 0.0;
float  g_hum         = 0.0;
bool   g_dht_ok      = false;
bool   g_net_dirty   = false;
bool   g_dht_dirty   = false;
bool   g_initialized = false;

// ── Section draw functions ─────────────────────────────────────────────────

void drawStaticLayout() {
  tft_fillScreen(BLACK);
  tft_fillRect(0,  28,  320, 2, BLUE);
  tft_fillRect(0,  66,  320, 2, BLUE);
  tft_fillRect(0,  104, 320, 2, BLUE);
  tft_fillRect(0,  172, 320, 2, BLUE);
  // Static labels — drawn once only
  tft_drawText(8,  34,  "SSID",     CYAN,   BLACK, 2);
  tft_drawText(8,  72,  "IP",       CYAN,   BLACK, 2);
  tft_drawText(8,  110, "TEMP",     ORANGE, BLACK, 2);
  tft_drawText(8,  178, "HUMIDITY", ORANGE, BLACK, 2);
}

void drawDateTimeRow() {
  tft_clearRow(4, 22);
  tft_drawText(8,   4, g_date.c_str(), MAGENTA, BLACK, 2);
  tft_drawText(184, 4, g_time.c_str(), MAGENTA, BLACK, 2);
}

void drawNetworkValues() {
  tft_clearRow(50, 14);
  tft_clearRow(86, 14);
  tft_drawText(80, 34, g_ssid.c_str(), WHITE, BLACK, 2);
  tft_drawText(56, 72, g_ip.c_str(),   WHITE, BLACK, 2);
}

void drawDHTValues() {
  tft_clearRow(128, 42);
  tft_clearRow(196, 42);
  if (g_dht_ok) {
    const float TEMP_OFFSET_F = -1.0;
    const float HUM_OFFSET    = -6.0;  // adjust as needed

    float tempF = (g_temp * 9.0 / 5.0) + 32.0 + TEMP_OFFSET_F;
    float humC  = g_hum + HUM_OFFSET;

    char tbuf[16], hbuf[16];
    int t_int  = (int)tempF;
    int t_frac = abs((int)((tempF - t_int) * 10));
    int h_int  = (int)humC;
    int h_frac = abs((int)((humC  - h_int) * 10));
    snprintf(tbuf, sizeof(tbuf), "%d.%d^F",  t_int, t_frac);
    snprintf(hbuf, sizeof(hbuf), "%d.%d%%",  h_int, h_frac);

    // Send sensor values back to Python for logging
    Bridge.call("update_sensor", String(tbuf), String(hbuf));

    tft_drawText(8, 128, tbuf, YELLOW, BLACK, 3);
    tft_drawText(8, 196, hbuf, YELLOW, BLACK, 3);
  } else {
    tft_drawText(8, 128, "ERR", RED, BLACK, 3);
    Bridge.call("update_sensor", String("ERR"), String("ERR"));
  }
}

// ── Bridge handler — store only, no drawing ────────────────────────────────

void set_network_info(String ssid, String ip, String date, String tim) {
  g_ssid      = ssid;
  g_ip        = ip;
  g_date      = date;
  g_time      = tim;
  g_net_dirty = true;
}

// ── Setup / loop ───────────────────────────────────────────────────────────

void setup() {
  tft_init();
  tft_fillScreen(BLACK);
  tft_drawText(8, 106, "Hello World", YELLOW, BLACK, 4);

  Bridge.begin();
  Bridge.provide("set_network_info", set_network_info);
}

void loop() {
  Bridge.update();

  if (!g_initialized) {
    static uint32_t startWait = millis();
    if (millis() - startWait > 2000) {
      drawStaticLayout();
      g_initialized = true;
      g_net_dirty   = true;
      g_dht_dirty   = true;
    }
  }

  if (!g_initialized) return;

  if (g_net_dirty) {
    drawDateTimeRow();
    drawNetworkValues();
    g_net_dirty = false;
  }

  static uint32_t lastDHT = 0;
  if (millis() - lastDHT > 60000) {
    lastDHT = millis();
    float t, h;
    g_dht_ok = dht_read(t, h);
    if (g_dht_ok) { g_temp = t; g_hum = h; }
    g_dht_dirty = true;
  }

  if (g_dht_dirty) {
    drawDHTValues();
    g_dht_dirty = false;
  }
}
