#include <Arduino_GFX_Library.h>
#include <Arduino_RouterBridge.h>

#define TFT_RD A0
#define TFT_WR A1
#define TFT_DC A2
#define TFT_CS A3
#define TFT_RST A4

Arduino_DataBus *bus = new Arduino_SWPAR8(TFT_DC, TFT_CS, TFT_WR, TFT_RD, 8, 9, 2, 3, 4, 5, 6, 7);
Arduino_GFX *gfx = new Arduino_ILI9486(bus, TFT_RST, 1);

#define COL_BG 0x0000
#define COL_CARD 0x10A2
#define COL_BORDER 0x4228
#define COL_LABEL 0x9CD3
#define COL_GEAR_LIME 0x9FE0
#define COL_AMBER 0xFD20
#define COL_CYAN 0x07FF
#define COL_GREEN 0x07E0
#define COL_RED 0xF800
#define COL_BLUE 0x1C9F

String curGear = "N", prevGear = "", curFlag = "none", prevFlag = "", curDelta = "-.---", prevDelta = "";
int curSpeed = 0, prevSpeed = -1, curRpm = 0, prevRpm = -1, curMaxRpm = 8500;
int curDsign = 0, prevDsign = -9, curDrs = 0, prevDrs = -1, curAbs = 0, prevAbs = -1, curTc = 0, prevTc = -1, curActive = 0, prevActive = -1;
int curT[4] = {0,0,0,0}, prevT[4] = {-1,-1,-1,-1};
float curP[4] = {0.0f,0.0f,0.0f,0.0f}, prevP[4] = {-1.0f,-1.0f,-1.0f,-1.0f};
float curFuel = 0.0f, prevFuel = -1.0f, curFuelLaps = 0.0f, prevFuelLaps = -1.0f, curBias = 58.0f, prevBias = -1.0f;

String nextTok(const String& s, int& pos) {
  int sep = s.indexOf('|', pos);
  if (sep < 0) { String out = s.substring(pos); pos = s.length(); return out; }
  String out = s.substring(pos, sep);
  pos = sep + 1;
  return out;
}

void drawGridBox(int x, int y, int w, int h, const char* title, uint16_t hdrCol = COL_CARD) {
  gfx->fillRoundRect(x, y, w, h, 6, COL_BG);
  gfx->drawRoundRect(x, y, w, h, 6, COL_BORDER);
  gfx->fillRoundRect(x + 1, y + 1, w - 2, 22, 5, hdrCol);
  gfx->setTextColor(RGB565_WHITE, hdrCol);
  gfx->setTextSize(1);
  gfx->setCursor(x + (w - (int)strlen(title) * 6) / 2, y + 7);
  gfx->print(title);
}

void drawStaticLayout() {
  gfx->fillScreen(COL_BG);
  gfx->drawRect(2, 2, 476, 316, COL_BORDER);
  drawGridBox(8, 8, 142, 92, "FUEL / LAPS", 0x1926);
  drawGridBox(8, 108, 142, 92, "LIGHTS / FLAG", 0x1926);
  drawGridBox(8, 208, 142, 102, "LAP DELTA", 0x1926);

  drawGridBox(158, 8, 164, 60, "SPEED KM/H", COL_CARD);
  gfx->fillRoundRect(158, 72, 164, 108, 8, COL_BG);
  gfx->drawRoundRect(158, 72, 164, 108, 8, RGB565_WHITE);
  drawGridBox(158, 184, 164, 100, "TYRES (C / PSI)", 0x1926);
  gfx->fillRoundRect(158, 288, 164, 22, 5, COL_CARD);

  drawGridBox(330, 8, 142, 92, "ENGINE RPM", 0x4000);
  drawGridBox(330, 108, 142, 92, "DRS / BIAS", 0x1926);
  drawGridBox(330, 208, 142, 102, "ABS  |  TC", 0x1926);
}

void drawTyreCell(int x, int y, int temp, float psi) {
  char buf[16];
  uint16_t bg = (temp <= 0) ? 0x18E3 : ((temp < 60) ? COL_BLUE : ((temp <= 95) ? COL_GREEN : COL_RED));
  uint16_t fg = (bg == COL_GREEN) ? COL_BG : RGB565_WHITE;
  gfx->fillRoundRect(x, y, 74, 33, 4, bg);
  gfx->setTextColor(fg, bg);
  gfx->setTextSize(2);
  snprintf(buf, sizeof(buf), "%3dC", temp);
  gfx->setCursor(x + 13, y + 2);
  gfx->print(buf);
  gfx->setTextSize(1);
  snprintf(buf, sizeof(buf), "%4.1f PSI", psi);
  gfx->setCursor(x + 13, y + 21);
  gfx->print(buf);
}

void renderTelemetry() {
  char buf[20];
  if (fabs(curFuel - prevFuel) >= 0.05f || fabs(curFuelLaps - prevFuelLaps) >= 0.1f) {
    prevFuel = curFuel; prevFuelLaps = curFuelLaps;
    snprintf(buf, sizeof(buf), "%5.2f", curFuel);
    gfx->setTextColor((curFuel > 0.0f && curFuel < 3.0f) ? COL_RED : RGB565_WHITE, COL_BG);
    gfx->setTextSize(3); gfx->setCursor(26, 40); gfx->print(buf);
    snprintf(buf, sizeof(buf), "EST: %4.1f LAPS", curFuelLaps);
    gfx->setTextColor(COL_CYAN, COL_BG);
    gfx->setTextSize(1); gfx->setCursor(34, 76); gfx->print(buf);
  }
  if (curFlag != prevFlag || curActive != prevActive) {
    prevFlag = curFlag;
    gfx->fillRect(14, 134, 130, 60, COL_BG);
    uint16_t lBg = curActive ? COL_BLUE : 0x18E3;
    gfx->fillRoundRect(18, 138, 122, 24, 4, lBg);
    gfx->setTextColor(RGB565_WHITE, lBg);
    gfx->setTextSize(2); gfx->setCursor(24, 143);
    gfx->print(curActive ? "LIGHTS ON" : "LIGHTS OFF");

    uint16_t fBg = COL_GREEN, fFg = COL_BG;
    const char* fTxt = "GREEN FLAG";
    if (curFlag == "yellow") { fBg = COL_AMBER; fTxt = "YELLOW FLG"; }
    else if (curFlag == "blue") { fBg = COL_BLUE; fFg = RGB565_WHITE; fTxt = "BLUE FLAG"; }
    else if (curFlag == "red") { fBg = COL_RED; fFg = RGB565_WHITE; fTxt = "RED FLAG"; }
    else if (curFlag == "pit") { fBg = COL_AMBER; fTxt = "PIT LIMIT"; }
    gfx->fillRoundRect(18, 168, 122, 24, 4, fBg);
    gfx->setTextColor(fFg, fBg);
    gfx->setTextSize(2); gfx->setCursor(20, 173); gfx->print(fTxt);
  }
  if (curDelta != prevDelta || curDsign != prevDsign) {
    prevDelta = curDelta; prevDsign = curDsign;
    uint16_t dBg = (curDsign < 0) ? COL_GREEN : ((curDsign > 0) ? COL_RED : 0x18E3);
    uint16_t dFg = (curDsign < 0) ? COL_BG : ((curDsign > 0) ? RGB565_WHITE : COL_LABEL);
    gfx->fillRoundRect(16, 238, 126, 62, 6, dBg);
    gfx->setTextColor(dFg, dBg);
    gfx->setTextSize(3);
    gfx->setCursor(16 + max(4, (126 - (int)curDelta.length() * 18) / 2), 258);
    gfx->print(curDelta);
  }
  if (curSpeed != prevSpeed) {
    prevSpeed = curSpeed;
    snprintf(buf, sizeof(buf), "%3d", curSpeed);
    gfx->setTextColor(RGB565_WHITE, COL_BG);
    gfx->setTextSize(3); gfx->setCursor(213, 35); gfx->print(buf);
  }
  if (curGear != prevGear) {
    prevGear = curGear;
    gfx->fillRect(184, 82, 112, 88, COL_BG);
    uint16_t gCol = (curGear == "R" || curGear == "-1") ? COL_AMBER : ((curGear == "N" || curGear.length() == 0) ? COL_CYAN : COL_GEAR_LIME);
    gfx->setTextColor(gCol, COL_BG);
    gfx->setTextSize(9); gfx->setCursor(214, 91);
    gfx->print((curGear == "-1") ? "R" : ((curGear.length() == 0) ? "N" : curGear));
  }
  for (int i = 0; i < 4; i++) {
    if (curT[i] != prevT[i] || fabs(curP[i] - prevP[i]) >= 0.05f) {
      prevT[i] = curT[i]; prevP[i] = curP[i];
      drawTyreCell((i % 2 == 0) ? 164 : 242, (i < 2) ? 211 : 247, curT[i], curP[i]);
    }
  }
  if (curRpm != prevRpm) {
    prevRpm = curRpm;
    snprintf(buf, sizeof(buf), "%5d", curRpm);
    gfx->setTextColor((curMaxRpm > 0 && curRpm >= (int)(curMaxRpm * 0.94f)) ? COL_RED : COL_AMBER, COL_BG);
    gfx->setTextSize(3); gfx->setCursor(352, 50); gfx->print(buf);
  }
  if (curDrs != prevDrs || fabs(curBias - prevBias) >= 0.1f) {
    prevDrs = curDrs; prevBias = curBias;
    uint16_t dBg = (curDrs > 0) ? COL_GREEN : 0x18E3;
    gfx->fillRoundRect(342, 138, 118, 28, 5, dBg);
    gfx->setTextColor((curDrs > 0) ? COL_BG : COL_LABEL, dBg);
    gfx->setTextSize(2); gfx->setCursor(382, 145); gfx->print("DRS");
    snprintf(buf, sizeof(buf), "BB: %4.1f%%", curBias);
    gfx->setTextColor(RGB565_WHITE, COL_BG);
    gfx->setTextSize(2); gfx->setCursor(344, 174); gfx->print(buf);
  }
  if (curAbs != prevAbs || curTc != prevTc) {
    prevAbs = curAbs; prevTc = curTc;
    snprintf(buf, sizeof(buf), "%2d | %-2d", curAbs, curTc);
    gfx->setTextColor(COL_CYAN, COL_BG);
    gfx->setTextSize(3); gfx->setCursor(338, 252); gfx->print(buf);
  }
  if (curActive != prevActive) {
    prevActive = curActive;
    gfx->fillRoundRect(158, 288, 164, 22, 5, COL_CARD);
    gfx->setTextColor(curActive ? COL_GREEN : COL_AMBER, COL_CARD);
    gfx->setTextSize(2); gfx->setCursor(192, 292);
    gfx->print(curActive ? "OSW LIVE" : "STANDBY");
  }
}

void setup() { gfx->begin(); drawStaticLayout(); renderTelemetry(); Bridge.begin(); }

void loop() {
  String raw;
  if (Bridge.call("get_telemetry").result(raw)) {
    int pos = 0;
    curActive = nextTok(raw, pos).toInt();
    curGear = nextTok(raw, pos);
    curRpm = nextTok(raw, pos).toInt();
    curMaxRpm = nextTok(raw, pos).toInt();
    curSpeed = nextTok(raw, pos).toInt();
    curFuel = nextTok(raw, pos).toFloat();
    curFuelLaps = nextTok(raw, pos).toFloat();
    curFlag = nextTok(raw, pos);
    curDelta = nextTok(raw, pos);
    curDsign = nextTok(raw, pos).toInt();
    curDrs = nextTok(raw, pos).toInt();
    curAbs = nextTok(raw, pos).toInt();
    curTc = nextTok(raw, pos).toInt();
    curBias = nextTok(raw, pos).toFloat();
    for (int i = 0; i < 4; i++) curT[i] = nextTok(raw, pos).toInt();
    for (int i = 0; i < 4; i++) curP[i] = nextTok(raw, pos).toFloat();
    renderTelemetry();
  }
  delay(20);
}
