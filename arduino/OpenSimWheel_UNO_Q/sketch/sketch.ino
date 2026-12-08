#include <Arduino_GFX_Library.h>
#include <Arduino_RouterBridge.h>

#define TFT_RD A0
#define TFT_WR A1
#define TFT_DC A2
#define TFT_CS A3
#define TFT_RST A4

Arduino_DataBus *bus = new Arduino_SWPAR8(TFT_DC, TFT_CS, TFT_WR, TFT_RD, 8, 9, 2, 3, 4, 5, 6, 7);
Arduino_GFX *gfx = new Arduino_ILI9486(bus, TFT_RST, 1);

#define COL_BG      0x0000
#define COL_BORDER  0x5AEB
#define COL_DIM     0x2104
#define COL_LABEL   0x9CD3
#define COL_CYAN    0x05FF
#define COL_YELLOW  0xFFE0
#define COL_GOLD    0xFE40
#define COL_RED     0xF800
#define COL_GREEN   0x07E0
#define COL_BLUE    0x1B9F
#define COL_MAGENTA 0xF81F

String curGear = "N", prevGear = "", curFlag = "none", prevFlag = "", curDelta = "-0.000", prevDelta = "";
String curLapStr = "00:00.000", prevLapStr = "", lastLapStr = "00:00.000", prevLastStr = "", bestLapStr = "00:00.000", prevBestStr = "";
int curSpeed = 0, prevSpeed = -1, curRpm = 0, prevRpm = -1, curMaxRpm = 8500;
int curDsign = 0, prevDsign = -9, curDrs = 0, prevDrs = -1, curAbs = 0, prevAbs = -1, curTc = 0, prevTc = -1;
int curPos = 1, prevPos = -1, curLapNum = 1, prevLapNum = -1, curFuelLaps = 0, prevFuelLaps = -1, curActive = 0, prevActive = -1;
int curT[4] = {0,0,0,0}, prevT[4] = {-1,-1,-1,-1};
float curP[4] = {0,0,0,0}, prevP[4] = {-1,-1,-1,-1};
float curFuel = 0.0f, prevFuel = -1.0f, curBias = 58.0f, prevBias = -1.0f, curErs = -1.0f, prevErs = -99.0f;
int curErsAct = 0, prevErsAct = -1, curErsChg = 0, prevErsChg = -1;

String nextTok(const String& s, int& pos) {
  int sep = s.indexOf('|', pos);
  if (sep < 0) { String out = s.substring(pos); pos = s.length(); return out; }
  String out = s.substring(pos, sep);
  pos = sep + 1;
  return out;
}

void drawTopBadge(int x, int y, int w, int h, uint16_t bg, const char* txt) {
  gfx->fillRoundRect(x, y, w, h, 6, bg);
  gfx->setTextColor(RGB565_WHITE, bg);
  gfx->setTextSize(1);
  gfx->setCursor(x + (w - (int)strlen(txt) * 6) / 2, y + 13);
  gfx->print(txt);
}

void drawBottomCard(int x, int y, int w, int h, uint16_t col, const char* title) {
  gfx->drawRoundRect(x, y, w, h, 8, col);
  int tw = (int)strlen(title) * 6 + 6;
  int tx = x + (w - tw) / 2;
  gfx->fillRect(tx, y - 3, tw, 9, COL_BG);
  gfx->setTextColor(col, COL_BG);
  gfx->setTextSize(1);
  gfx->setCursor(tx + 3, y - 3);
  gfx->print(title);
}

void drawStaticLayout() {
  gfx->fillScreen(COL_BG);
  gfx->drawRoundRect(6, 6, 174, 48, 8, COL_BORDER);
  drawTopBadge(12,  13, 38, 34, COL_BLUE, "LGT");
  drawTopBadge(54,  13, 38, 34, 0x4200,   "WET");
  drawTopBadge(96,  13, 38, 34, 0x0333,   "WIP");
  drawTopBadge(138, 13, 36, 34, 0x0400,   "IGN");

  drawBottomCard(6, 62, 174, 180, COL_BORDER, "TIRES");
  gfx->fillRoundRect(64, 144, 58, 16, 4, COL_DIM);
  gfx->setTextColor(RGB565_WHITE, COL_DIM);
  gfx->setTextSize(1);
  gfx->setCursor(76, 148);
  gfx->print("DRY 1");

  gfx->drawRoundRect(186, 44, 108, 148, 8, COL_BORDER);
  gfx->fillRoundRect(190, 198, 100, 26, 4, RGB565_WHITE);

  gfx->drawRoundRect(300, 6, 174, 48, 8, COL_BORDER);
  gfx->setTextColor(COL_LABEL, COL_BG);
  gfx->setTextSize(1);
  gfx->setCursor(312, 41); gfx->print("POS");
  gfx->setCursor(352, 41); gfx->print("LAP");
  gfx->setCursor(404, 41); gfx->print("STATUS");

  drawBottomCard(300, 62, 174, 180, COL_BORDER, "LAP TIMES");
  gfx->setTextColor(COL_LABEL, COL_BG);
  gfx->setTextSize(1);
  gfx->setCursor(394, 114); gfx->print("CURRENT LAP");
  gfx->setCursor(412, 170); gfx->print("LAST LAP");
  gfx->setCursor(412, 226); gfx->print("BEST LAP");

  drawBottomCard(6,   252, 56, 62, COL_CYAN,   "TC");
  drawBottomCard(68,  252, 56, 62, COL_YELLOW, "ABS");
  drawBottomCard(130, 252, 82, 62, COL_RED,    "BB");
  drawBottomCard(218, 252, 56, 62, COL_GREEN,  "DRS");
  drawBottomCard(280, 252, 194, 62, COL_BORDER, "FUEL");
  gfx->setTextColor(COL_LABEL, COL_BG);
  gfx->setTextSize(1);
  gfx->setCursor(298, 300); gfx->print("LITRES");
  gfx->setCursor(370, 300); gfx->print("LAPS");
  gfx->setCursor(426, 300); gfx->print("MODE");
}

void drawTyreQuad(int idx, int x, int y, int temp, float psi) {
  char buf[12];
  uint16_t barCol = (temp <= 0) ? COL_DIM : ((temp < 60) ? COL_BLUE : ((temp <= 95) ? COL_GREEN : COL_RED));
  snprintf(buf, sizeof(buf), "%4.1f", psi);
  gfx->setTextColor(RGB565_WHITE, COL_BG);
  gfx->setTextSize(2);
  gfx->setCursor(x + 12, (idx < 2) ? y + 4 : y + 36);
  gfx->print(buf);
  snprintf(buf, sizeof(buf), "%3dC", temp);
  gfx->setTextColor(COL_LABEL, COL_BG);
  gfx->setTextSize(1);
  int ty = (idx < 2) ? y + 34 : y + 8;
  if (idx % 2 == 0) {
    gfx->setCursor(x + 8, ty + 6); gfx->print(buf);
    gfx->fillRect(x + 48, ty, 12, 20, barCol);
  } else {
    gfx->fillRect(x + 12, ty, 12, 20, barCol);
    gfx->setCursor(x + 30, ty + 6); gfx->print(buf);
  }
}

void renderTelemetry() {
  char buf[20];
  if (curDelta != prevDelta || curDsign != prevDsign) {
    prevDelta = curDelta; prevDsign = curDsign;
    uint16_t dBg = (curDsign < 0) ? COL_GREEN : ((curDsign > 0) ? COL_RED : COL_DIM);
    uint16_t dFg = (curDsign < 0) ? COL_BG : RGB565_WHITE;
    gfx->fillRoundRect(186, 6, 108, 32, 6, dBg);
    gfx->setTextColor(dFg, dBg);
    gfx->setTextSize(2);
    int tx = 186 + max(4, (108 - (int)curDelta.length() * 12) / 2);
    gfx->setCursor(tx, 15);
    gfx->print(curDelta);
  }
  if (curGear != prevGear) {
    prevGear = curGear;
    gfx->fillRect(204, 58, 72, 92, COL_BG);
    gfx->setTextColor(RGB565_WHITE, COL_BG);
    gfx->setTextSize(11);
    gfx->setCursor(210, 62);
    gfx->print((curGear == "-1") ? "R" : ((curGear.length() == 0) ? "N" : curGear));
  }
  if (curRpm != prevRpm) {
    prevRpm = curRpm;
    snprintf(buf, sizeof(buf), "%5d", curRpm);
    gfx->setTextColor(COL_LABEL, COL_BG);
    gfx->setTextSize(2);
    gfx->setCursor(210, 166);
    gfx->print(buf);
  }
  if (curSpeed != prevSpeed) {
    prevSpeed = curSpeed;
    snprintf(buf, sizeof(buf), "%3d", curSpeed);
    gfx->setTextColor(COL_BG, RGB565_WHITE);
    gfx->setTextSize(2);
    gfx->setCursor(222, 204);
    gfx->print(buf);
  }
  if (curFlag != prevFlag) {
    prevFlag = curFlag;
    uint16_t fBg = COL_GREEN, fFg = COL_BG;
    const char* fTxt = "GRN";
    if (curFlag == "y") { fBg = COL_YELLOW; fTxt = "YEL"; }
    else if (curFlag == "b") { fBg = COL_BLUE; fFg = RGB565_WHITE; fTxt = "BLU"; }
    else if (curFlag == "r") { fBg = COL_RED; fFg = RGB565_WHITE; fTxt = "RED"; }
    else if (curFlag == "p") { fBg = COL_GOLD; fTxt = "PIT"; }
    gfx->fillRoundRect(220, 228, 40, 16, 3, fBg);
    gfx->setTextColor(fFg, fBg);
    gfx->setTextSize(1);
    gfx->setCursor(231, 232);
    gfx->print(fTxt);
  }
  for (int i = 0; i < 4; i++) {
    if (curT[i] != prevT[i] || fabs(curP[i] - prevP[i]) >= 0.05f) {
      prevT[i] = curT[i]; prevP[i] = curP[i];
      drawTyreQuad(i, (i % 2 == 0) ? 14 : 96, (i < 2) ? 76 : 168, curT[i], curP[i]);
    }
  }
  if (curPos != prevPos || curLapNum != prevLapNum || curActive != prevActive) {
    prevPos = curPos; prevLapNum = curLapNum; prevActive = curActive;
    gfx->setTextColor(RGB565_WHITE, COL_BG);
    gfx->setTextSize(2);
    snprintf(buf, sizeof(buf), "%02d", curPos); gfx->setCursor(310, 18); gfx->print(buf);
    snprintf(buf, sizeof(buf), "%02d", curLapNum); gfx->setCursor(350, 18); gfx->print(buf);
    gfx->setTextColor(curActive ? COL_GREEN : COL_GOLD, COL_BG);
    gfx->setCursor(400, 18); gfx->print(curActive ? "LIVE" : "WAIT");
    drawTopBadge(138, 13, 36, 34, curActive ? 0x0400 : COL_DIM, "IGN");
  }
  if (curLapStr != prevLapStr) {
    prevLapStr = curLapStr;
    gfx->setTextColor(RGB565_WHITE, COL_BG);
    gfx->setTextSize(3);
    gfx->setCursor(308, 84); gfx->print(curLapStr);
  }
  if (lastLapStr != prevLastStr) {
    prevLastStr = lastLapStr;
    gfx->setTextColor(COL_GOLD, COL_BG);
    gfx->setTextSize(3);
    gfx->setCursor(308, 140); gfx->print(lastLapStr);
  }
  if (bestLapStr != prevBestStr) {
    prevBestStr = bestLapStr;
    gfx->setTextColor(COL_MAGENTA, COL_BG);
    gfx->setTextSize(3);
    gfx->setCursor(308, 196); gfx->print(bestLapStr);
  }
  if (curTc != prevTc) {
    prevTc = curTc;
    snprintf(buf, sizeof(buf), "%2d", curTc);
    gfx->setTextColor(COL_CYAN, COL_BG);
    gfx->setTextSize(3); gfx->setCursor(16, 274); gfx->print(buf);
  }
  if (curAbs != prevAbs) {
    prevAbs = curAbs;
    snprintf(buf, sizeof(buf), "%2d", curAbs);
    gfx->setTextColor(COL_YELLOW, COL_BG);
    gfx->setTextSize(3); gfx->setCursor(78, 274); gfx->print(buf);
  }
  if (fabs(curBias - prevBias) >= 0.1f) {
    prevBias = curBias;
    snprintf(buf, sizeof(buf), "%4.1f", curBias);
    gfx->setTextColor(COL_RED, COL_BG);
    gfx->setTextSize(3); gfx->setCursor(136, 274); gfx->print(buf);
  }
  if (curDrs != prevDrs) {
    prevDrs = curDrs;
    gfx->setTextColor(curDrs ? COL_GREEN : COL_DIM, COL_BG);
    gfx->setTextSize(3); gfx->setCursor(238, 274); gfx->print(curDrs ? "1" : "0");
  }
  if (fabs(curFuel - prevFuel) >= 0.1f || curFuelLaps != prevFuelLaps || fabs(curErs - prevErs) >= 0.5f || curErsAct != prevErsAct || curErsChg != prevErsChg) {
    prevFuel = curFuel; prevFuelLaps = curFuelLaps; prevErs = curErs; prevErsAct = curErsAct; prevErsChg = curErsChg;
    snprintf(buf, sizeof(buf), "%4.1f", curFuel);
    gfx->setTextColor(RGB565_WHITE, COL_BG);
    gfx->setTextSize(2); gfx->setCursor(292, 274); gfx->print(buf);
    snprintf(buf, sizeof(buf), "%2d", curFuelLaps);
    gfx->setCursor(366, 274); gfx->print(buf);
    gfx->fillRect(408, 270, 66, 38, COL_BG);
    if (curErs >= 0.0f) {
      uint16_t eCol = curErsAct ? COL_RED : (curErsChg ? COL_GREEN : COL_CYAN);
      snprintf(buf, sizeof(buf), "%3d%%", (int)roundf(curErs));
      gfx->setTextColor(eCol, COL_BG);
      gfx->setTextSize(2); gfx->setCursor(414, 274); gfx->print(buf);
      gfx->setTextSize(1); gfx->setCursor(422, 300);
      gfx->print(curErsAct ? "DEPLOY" : (curErsChg ? "REGEN" : "ERS"));
    } else {
      gfx->setTextColor(COL_GREEN, COL_BG);
      gfx->setTextSize(2); gfx->setCursor(418, 274); gfx->print("RACE");
      gfx->setTextColor(COL_LABEL, COL_BG);
      gfx->setTextSize(1); gfx->setCursor(426, 300); gfx->print("MODE");
    }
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
    curFuel = nextTok(raw, pos).toInt() / 10.0f;
    curFuelLaps = nextTok(raw, pos).toInt();
    curFlag = nextTok(raw, pos);
    curDelta = nextTok(raw, pos);
    curDsign = nextTok(raw, pos).toInt();
    curDrs = nextTok(raw, pos).toInt();
    curAbs = nextTok(raw, pos).toInt();
    curTc = nextTok(raw, pos).toInt();
    curBias = nextTok(raw, pos).toInt() / 10.0f;
    curLapStr = nextTok(raw, pos);
    lastLapStr = nextTok(raw, pos);
    bestLapStr = nextTok(raw, pos);
    curPos = nextTok(raw, pos).toInt();
    curLapNum = nextTok(raw, pos).toInt();
    for (int i = 0; i < 4; i++) curT[i] = nextTok(raw, pos).toInt();
    for (int i = 0; i < 4; i++) curP[i] = nextTok(raw, pos).toInt() / 10.0f;
    curErs = nextTok(raw, pos).toInt() / 10.0f;
    curErsAct = nextTok(raw, pos).toInt();
    curErsChg = nextTok(raw, pos).toInt();
    renderTelemetry();
  }
  delay(30);
}
