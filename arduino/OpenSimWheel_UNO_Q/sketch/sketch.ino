#include <Arduino_RouterBridge.h>

String curGear = "N", prevGear = "";
String curDelta = "-0.000", prevDelta = "";
String curLapStr = "00:00.000", prevLapStr = "";
String bestLapStr = "00:00.000", prevBestStr = "";

int curSpeed = 0, prevSpeed = -1;
int curRpm = 0, prevRpm = -1;
int curMaxRpm = 8500;
int curRpmPct = 0, prevRpmPct = -1;
int curDsign = 0, prevDsign = -9;
int curAbs = 0, prevAbs = -1;
int curTc = 0, prevTc = -1;
int curPos = 1, prevPos = -1;
int curLapNum = 1, prevLapNum = -1;
int curFuelLaps = 0, prevFuelLaps = -1;

int curT[4] = {0, 0, 0, 0}, prevT[4] = {-1, -1, -1, -1};
float curP[4] = {0, 0, 0, 0}, prevP[4] = {-1, -1, -1, -1};
float curFuel = 0.0f, prevFuel = -1.0f;
float curBias = 58.0f, prevBias = -1.0f;

void sendCmd(const String& cmd) {
  Serial1.print(cmd);
  Serial1.write(0xFF);
  Serial1.write(0xFF);
  Serial1.write(0xFF);
}

void setTxt(const char* obj, const String& val) {
  Serial1.print(obj);
  Serial1.print(".txt=\"");
  Serial1.print(val);
  Serial1.print("\"");
  Serial1.write(0xFF);
  Serial1.write(0xFF);
  Serial1.write(0xFF);
}

void setVal(const char* obj, int val) {
  Serial1.print(obj);
  Serial1.print(".val=");
  Serial1.print(val);
  Serial1.write(0xFF);
  Serial1.write(0xFF);
  Serial1.write(0xFF);
}

void setPco(const char* obj, uint16_t col565) {
  Serial1.print(obj);
  Serial1.print(".pco=");
  Serial1.print(col565);
  Serial1.write(0xFF);
  Serial1.write(0xFF);
  Serial1.write(0xFF);
}

String nextTok(const String& s, int& pos) {
  int sep = s.indexOf('|', pos);
  if (sep < 0) {
    String out = s.substring(pos);
    pos = s.length();
    return out;
  }
  String out = s.substring(pos, sep);
  pos = sep + 1;
  return out;
}

void renderNextion() {
  char buf[20];

  // Barra giri motore (0 - 100%)
  int idle = (int)(curMaxRpm * 0.35f);
  if (curRpm <= idle || curMaxRpm <= idle) {
    curRpmPct = 0;
  } else {
    curRpmPct = constrain((int)(((float)(curRpm - idle) / (float)(curMaxRpm - idle)) * 100.0f), 0, 100);
  }
  if (curRpmPct != prevRpmPct) {
    prevRpmPct = curRpmPct;
    setVal("rpmbar", curRpmPct);
    setPco("rpmbar", (curRpmPct >= 92) ? 63488 : ((curRpmPct >= 75) ? 65504 : 2016));
  }

  if (curRpm != prevRpm) {
    prevRpm = curRpm;
    snprintf(buf, sizeof(buf), "%d", curRpm);
    setTxt("rpm", buf);
    setVal("rpm", curRpm);
  }

  if (curGear != prevGear) {
    prevGear = curGear;
    setTxt("gear", (curGear == "-1") ? "R" : ((curGear.length() == 0) ? "N" : curGear));
  }

  if (curSpeed != prevSpeed) {
    prevSpeed = curSpeed;
    snprintf(buf, sizeof(buf), "%d", curSpeed);
    setTxt("speed", buf);
    setVal("speed", curSpeed);
  }

  if (curDelta != prevDelta || curDsign != prevDsign) {
    prevDelta = curDelta;
    prevDsign = curDsign;
    setTxt("delta", curDelta);
    setPco("delta", (curDsign < 0) ? 2016 : ((curDsign > 0) ? 63488 : 65535));
  }

  if (curLapStr != prevLapStr) { prevLapStr = curLapStr; setTxt("laptime", curLapStr); }
  if (bestLapStr != prevBestStr) { bestLapStr = curLapStr; setTxt("bestlaptime", bestLapStr); }

  if (curPos != prevPos) {
    prevPos = curPos;
    snprintf(buf, sizeof(buf), "%d", curPos);
    setTxt("pos", buf);
  }
  if (curLapNum != prevLapNum) {
    prevLapNum = curLapNum;
    snprintf(buf, sizeof(buf), "%d", curLapNum);
    setTxt("lap", buf);
  }

  if (curTc != prevTc) {
    prevTc = curTc;
    snprintf(buf, sizeof(buf), "%d", curTc);
    setTxt("tc", buf);
  }
  if (curAbs != prevAbs) {
    prevAbs = curAbs;
    snprintf(buf, sizeof(buf), "%d", curAbs);
    setTxt("abs", buf);
  }
  if (fabs(curBias - prevBias) >= 0.1f) {
    prevBias = curBias;
    snprintf(buf, sizeof(buf), "%.1f", curBias);
    setTxt("bbal", buf);
  }

  if (fabs(curFuel - prevFuel) >= 0.1f) {
    prevFuel = curFuel;
    snprintf(buf, sizeof(buf), "%.1f", curFuel);
    setTxt("fuel", buf);
  }
  if (curFuelLaps != prevFuelLaps) {
    prevFuelLaps = curFuelLaps;
    snprintf(buf, sizeof(buf), "%d", curFuelLaps);
    setTxt("fuellaps", buf);
  }

  // Gomme: 0=FL, 1=FR, 2=RL (BL), 3=RR (BR)
  const char* tNames[4] = {"tfltempc", "trftempc", "tbltempc", "tbrtempc"};
  const char* pNames[4] = {"tfltempf", "tfrtempf", "tbltempf", "tbrtempf"};
  for (int i = 0; i < 4; i++) {
    if (curT[i] != prevT[i]) {
      prevT[i] = curT[i];
      snprintf(buf, sizeof(buf), "%d", curT[i]);
      setTxt(tNames[i], buf);
      uint16_t tCol = (curT[i] <= 0) ? 65535 : ((curT[i] < 60) ? 31 : ((curT[i] <= 95) ? 2016 : 63488));
      setPco(tNames[i], tCol);
    }
    if (fabs(curP[i] - prevP[i]) >= 0.05f) {
      prevP[i] = curP[i];
      snprintf(buf, sizeof(buf), "%.1f", curP[i]);
      setTxt(pNames[i], buf);
    }
  }
}

void setup() {
  Serial1.begin(115200);
  delay(200);
  sendCmd("");
  sendCmd("baud=115200");
  sendCmd("page main");
  Bridge.begin();
}

void loop() {
  String raw;
  if (Bridge.call("get_telemetry").result(raw)) {
    int pos = 0;
    nextTok(raw, pos); // active
    curGear     = nextTok(raw, pos);
    curRpm      = nextTok(raw, pos).toInt();
    curMaxRpm   = nextTok(raw, pos).toInt();
    curSpeed    = nextTok(raw, pos).toInt();
    curFuel     = nextTok(raw, pos).toInt() / 10.0f;
    curFuelLaps = nextTok(raw, pos).toInt();
    nextTok(raw, pos); // flag
    curDelta    = nextTok(raw, pos);
    curDsign    = nextTok(raw, pos).toInt();
    nextTok(raw, pos); // drs
    curAbs      = nextTok(raw, pos).toInt();
    curTc       = nextTok(raw, pos).toInt();
    curBias     = nextTok(raw, pos).toInt() / 10.0f;
    curLapStr   = nextTok(raw, pos);
    nextTok(raw, pos); // lastLapStr
    bestLapStr  = nextTok(raw, pos);
    curPos      = nextTok(raw, pos).toInt();
    curLapNum   = nextTok(raw, pos).toInt();
    for (int i = 0; i < 4; i++) curT[i] = nextTok(raw, pos).toInt();
    for (int i = 0; i < 4; i++) curP[i] = nextTok(raw, pos).toInt() / 10.0f;
    renderNextion();
  }
  delay(25);
}
