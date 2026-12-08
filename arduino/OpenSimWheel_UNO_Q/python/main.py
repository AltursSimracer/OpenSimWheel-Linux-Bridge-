import json, socket, threading, time
from arduino.app_utils import *

sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.bind(("0.0.0.0", 20778))
sock.settimeout(0.2)

state = {"rpm": 0, "max_rpm": 8500, "speed": 0, "gear": "N", "fuel": 0.0, "fuel_laps": 0, "flag": "n", "drs": 0, "abs": 0, "tc": 0, "bias": 58.0, "delta": "-0.000", "d_sign": 0, "cur_t": "00:00.00", "last_t": "00:00.00", "best_t": "00:00.00", "pos": 1, "lap": 1, "tfl": 0, "tfr": 0, "trl": 0, "trr": 0, "ers": -1.0, "ers_act": 0, "ers_chg": 0, "pfl": 0.0, "pfr": 0.0, "prl": 0.0, "prr": 0.0, "active": 0}
ref = {"best_s1": 0.0, "best_s12": 0.0, "prev_best": 0.0, "last_seen_lap": 0.0}
last_rx = 0.0
lock = threading.Lock()

def fmt_lap(sec):
    if sec <= 0.001: return "00:00.00"
    m = int(sec // 60)
    s = sec - m * 60
    return f"{m:02d}:{s:05.2f}"

def compute_delta(best_lap, last_lap, s1, s2):
    if best_lap <= 0.0 and last_lap <= 0.0 and s1 <= 0.0:
        ref["best_s1"] = ref["best_s12"] = ref["prev_best"] = ref["last_seen_lap"] = 0.0
        return "-0.000", 0
    if last_lap > 0.0 and abs(last_lap - ref["last_seen_lap"]) > 0.001:
        base = ref["prev_best"] if ref["prev_best"] > 0.0 else best_lap
        ref["last_seen_lap"] = last_lap
        if best_lap > 0.0 and (ref["prev_best"] == 0.0 or best_lap < ref["prev_best"]):
            ref["prev_best"] = best_lap
        if base > 0.0:
            d = last_lap - base
            return f"{d:+.3f}", (-1 if d < -0.001 else (1 if d > 0.001 else 0))
    if s1 > 0.0 and s2 > 0.0:
        s12 = s1 + s2
        if ref["best_s12"] <= 0.0:
            ref["best_s12"] = s12
            return "-0.000", 0
        d = s12 - ref["best_s12"]
        if d < 0.0: ref["best_s12"] = s12
        return f"{d:+.3f}", (-1 if d < -0.001 else (1 if d > 0.001 else 0))
    if s1 > 0.0 and s2 <= 0.0:
        if ref["best_s1"] <= 0.0:
            ref["best_s1"] = s1
            return "-0.000", 0
        d = s1 - ref["best_s1"]
        if d < 0.0: ref["best_s1"] = s1
        return f"{d:+.3f}", (-1 if d < -0.001 else (1 if d > 0.001 else 0))
    return state["delta"], state["d_sign"]

def udp_loop():
    global last_rx
    while True:
        try:
            data, _ = sock.recvfrom(1024)
            msg = json.loads(data.decode("utf-8", errors="ignore"))
            if msg.get("protocol") == "OSW_OPEN_TELEMETRY_V1":
                with lock:
                    for k in ("rpm", "speed", "drs", "abs", "tc", "pos", "lap", "tfl", "tfr", "trl", "trr"): state[k] = int(msg.get(k, 0))
                    for k in ("pfl", "pfr", "prl", "prr"): state[k] = float(msg.get(k, 0.0))
                    state["max_rpm"] = max(1, int(msg.get("max_rpm", 8500)))
                    state["gear"] = str(msg.get("gear", "N"))
                    state["fuel"] = float(msg.get("fuel", 0.0))
                    state["fuel_laps"] = int(round(float(msg.get("fuel_laps", 0.0))))
                    fl = str(msg.get("flag", "none"))
                    state["flag"] = fl[0] if fl in ("yellow", "blue", "red", "pit") else "n"
                    state["bias"] = float(msg.get("bias", 58.0))
                    state["ers"] = float(msg.get("ers", -1.0))
                    state["ers_act"] = int(msg.get("ers_active", 0))
                    state["ers_chg"] = int(msg.get("ers_charging", 0))
                    bl, ll = float(msg.get("best_lap", 0.0)), float(msg.get("last_lap", 0.0))
                    state["cur_t"] = fmt_lap(float(msg.get("cur_lap", 0.0)))
                    state["last_t"] = fmt_lap(ll)
                    state["best_t"] = fmt_lap(bl)
                    state["delta"], state["d_sign"] = compute_delta(bl, ll, float(msg.get("s1", 0.0)), float(msg.get("s2", 0.0)))
                    state["active"] = 1
                    last_rx = time.monotonic()
        except socket.timeout:
            with lock:
                if time.monotonic() - last_rx > 2.0: state["active"] = 0
        except Exception:
            pass

threading.Thread(target=udp_loop, daemon=True).start()

def get_telemetry() -> str:
    with lock:
        return f"{state['active']}|{state['gear']}|{state['rpm']}|{state['max_rpm']}|{state['speed']}|{int(round(state['fuel']*10))}|{state['fuel_laps']}|{state['flag']}|{state['delta']}|{state['d_sign']}|{state['drs']}|{state['abs']}|{state['tc']}|{int(round(state['bias']*10))}|{state['cur_t']}|{state['last_t']}|{state['best_t']}|{state['pos']}|{state['lap']}|{state['tfl']}|{state['tfr']}|{state['trl']}|{state['trr']}|{int(round(state['pfl']*10))}|{int(round(state['pfr']*10))}|{int(round(state['prl']*10))}|{int(round(state['prr']*10))}|{int(round(state['ers']*10))}|{state['ers_act']}|{state['ers_chg']}"

Bridge.provide("get_telemetry", get_telemetry)
App.run()
