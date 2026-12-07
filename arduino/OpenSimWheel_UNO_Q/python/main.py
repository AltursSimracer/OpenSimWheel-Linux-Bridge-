import json, socket, threading, time
from arduino.app_utils import *

sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.bind(("0.0.0.0", 20778))
sock.settimeout(0.2)

state = {"rpm": 0, "max_rpm": 8500, "speed": 0, "gear": "N", "fuel": 0.0, "fuel_laps": 0.0, "flag": "none", "ers": 0, "drs": 0, "abs": 0, "tc": 0, "bias": 58.0, "active": 0}
last_rx = 0.0
lock = threading.Lock()

def udp_loop():
    global last_rx
    while True:
        try:
            data, _ = sock.recvfrom(1024)
            msg = json.loads(data.decode("utf-8", errors="ignore"))
            if msg.get("protocol") == "OSW_OPEN_TELEMETRY_V1":
                with lock:
                    for k in ("rpm", "speed", "ers", "drs", "abs", "tc"): state[k] = int(msg.get(k, 0))
                    state["max_rpm"] = max(1, int(msg.get("max_rpm", 8500)))
                    state["gear"] = str(msg.get("gear", "N"))
                    state["fuel"] = float(msg.get("fuel", 0.0))
                    state["fuel_laps"] = float(msg.get("fuel_laps", 0.0))
                    state["flag"] = str(msg.get("flag", "none"))
                    state["bias"] = float(msg.get("bias", 58.0))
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
        return f"{state['active']}|{state['gear']}|{state['rpm']}|{state['max_rpm']}|{state['speed']}|{state['fuel']:.2f}|{state['fuel_laps']:.1f}|{state['flag']}|{state['ers']}|{state['drs']}|{state['abs']}|{state['tc']}|{state['bias']:.1f}"

Bridge.provide("get_telemetry", get_telemetry)
App.run()
