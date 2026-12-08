import bisect
import json
import os
import re
from dataclasses import dataclass, field, asdict
from typing import List, Optional, Dict, Any

@dataclass
class LapTrace:
    lap_number: int
    total_time: float
    source: str
    distances: List[float] = field(default_factory=list)
    times: List[float] = field(default_factory=list)

    def add_point(self, distance: float, current_time: float):
        if not self.distances or distance > self.distances[-1]:
            self.distances.append(distance)
            self.times.append(current_time)

    def get_time_at_distance(self, target_distance: float) -> Optional[float]:
        if not self.distances:
            return None
        if target_distance <= self.distances[0]:
            return self.times[0]
        if target_distance >= self.distances[-1]:
            return self.times[-1]

        idx = bisect.bisect_left(self.distances, target_distance)
        d0, d1 = self.distances[idx - 1], self.distances[idx]
        t0, t1 = self.times[idx - 1], self.times[idx]

        if d1 == d0:
            return t0
        ratio = (target_distance - d0) / (d1 - d0)
        return t0 + ratio * (t1 - t0)

    def save_to_file(self, filepath: str):
        os.makedirs(os.path.dirname(filepath), exist_ok=True)
        with open(filepath, "w", encoding="utf-8") as f:
            json.dump(asdict(self), f)

    @classmethod
    def load_from_file(cls, filepath: str) -> Optional["LapTrace"]:
        if not os.path.exists(filepath):
            return None
        try:
            with open(filepath, "r", encoding="utf-8") as f:
                data = json.load(f)
            return cls(
                lap_number=data.get("lap_number", 0),
                total_time=data["total_time"],
                source=data.get("source", "SAVED_BEST"),
                distances=data["distances"],
                times=data["times"]
            )
        except Exception:
            return None


class DeltaTracker:
    def __init__(self, ref_dir: str = "references"):
        self.ref_dir = ref_dir
        self.track_id: str = "unknown_track"
        self.car_id: str = "unknown_car"

        self.current_lap_num: int = 0
        self.current_trace: Optional[LapTrace] = None
        self.last_valid_lap: Optional[LapTrace] = None
        self.session_best_lap: Optional[LapTrace] = None
        self.external_ref_lap: Optional[LapTrace] = None
        self.prev_lap_status: str = "NONE"

    def _get_ref_filepath(self) -> str:
        safe_track = re.sub(r"[^a-zA-Z0-9_-]", "_", self.track_id.lower())
        safe_car = re.sub(r"[^a-zA-Z0-9_-]", "_", self.car_id.lower())
        return os.path.join(self.ref_dir, f"{safe_track}__{safe_car}.json")

    def configure_session(self, track_id: str, car_id: str):
        """Chiama questo metodo quando cambi pista/auto o inizi una sessione."""
        self.track_id = track_id or "unknown_track"
        self.car_id = car_id or "unknown_car"
        self.reset_session()

        # Carica automaticamente il record salvato per questa combo pista+auto
        saved = LapTrace.load_from_file(self._get_ref_filepath())
        if saved:
            self.external_ref_lap = saved
            print(f"[DeltaTracker] Riferimento esterno caricato: {saved.total_time:.3f}s")

    def load_external_reference(self, trace: LapTrace):
        self.external_ref_lap = trace

    def reset_session(self):
        self.current_lap_num = 0
        self.current_trace = None
        self.last_valid_lap = None
        self.session_best_lap = None
        self.prev_lap_status = "NONE"

    def update(
        self,
        lap_num: int,
        lap_distance: float,
        current_lap_time: float,
        last_lap_time: float,
        is_lap_valid: bool,
        is_in_pit: bool
    ) -> Dict[str, Any]:
        if lap_num > self.current_lap_num:
            self._on_lap_completed(last_lap_time, is_lap_valid, is_in_pit)
            self.current_lap_num = lap_num
            self.current_trace = LapTrace(
                lap_number=lap_num,
                total_time=0.0,
                source=f"LAP_{lap_num}"
            )

        if self.current_trace and not is_in_pit and is_lap_valid:
            self.current_trace.add_point(lap_distance, current_lap_time)

        d_last = self._compute_single_delta(
            self.last_valid_lap, lap_num, lap_distance, current_lap_time, is_lap_valid, is_in_pit, "VS_LAST_LAP"
        )
        d_best = self._compute_single_delta(
            self.session_best_lap, lap_num, lap_distance, current_lap_time, is_lap_valid, is_in_pit, "VS_SESSION_BEST"
        )
        d_ext = self._compute_single_delta(
            self.external_ref_lap, lap_num, lap_distance, current_lap_time, is_lap_valid, is_in_pit, "VS_EXTERNAL_REF"
        )

        last_time = self.last_valid_lap.total_time if self.last_valid_lap else 0.0
        best_time = self.session_best_lap.total_time if self.session_best_lap else 0.0

        pred_time = 0.0
        if best_time > 0 and not is_in_pit:
            ref_t = self.session_best_lap.get_time_at_distance(lap_distance)
            if ref_t is not None:
                pred_time = best_time + (current_lap_time - ref_t)

        return {
            "lap_current": lap_num,
            "lap_valid": is_lap_valid,
            "in_pit": is_in_pit,
            "lap_times": {
                "last": round(last_time, 3),
                "best": round(best_time, 3),
                "predicted": round(pred_time, 3),
                "predicted_valid": is_lap_valid
            },
            "deltas": {
                "vs_last_lap": d_last,
                "vs_session_best": d_best,
                "vs_external_ref": d_ext
            },
            "udp_sf1000_delta_ms": int((d_best["value"] or 0.0) * 1000)
        }

    def _on_lap_completed(self, last_lap_time: float, was_valid: bool, was_pit: bool):
        if self.current_trace is None or last_lap_time <= 0:
            return
        if was_pit:
            self.prev_lap_status = "PIT"
            return
        if not was_valid:
            self.prev_lap_status = "INVALID"
            return

        self.current_trace.total_time = last_lap_time
        self.prev_lap_status = "VALID"
        self.last_valid_lap = self.current_trace

        # Aggiorna il Best Lap di sessione
        if self.session_best_lap is None or last_lap_time < self.session_best_lap.total_time:
            self.session_best_lap = self.current_trace

        # Se batti il record assoluto salvato per questa pista+auto, salvalo su disco!
        if self.external_ref_lap is None or last_lap_time < self.external_ref_lap.total_time:
            self.current_trace.source = "ALL_TIME_BEST"
            self.external_ref_lap = self.current_trace
            self.current_trace.save_to_file(self._get_ref_filepath())
            print(f"[DeltaTracker] Nuovo record salvato su disco: {last_lap_time:.3f}s")

    def _compute_single_delta(
        self,
        ref: Optional[LapTrace],
        lap_num: int,
        dist: float,
        curr_time: float,
        is_valid: bool,
        is_pit: bool,
        mode: str
    ) -> Dict[str, Any]:
        if is_pit:
            return {"available": False, "value": None, "reason": "PIT_LANE_ACTIVE"}
        if not is_valid:
            return {"available": False, "value": None, "reason": "CURRENT_LAP_INVALID"}
        if ref is None:
            if mode == "VS_EXTERNAL_REF":
                reason = "NO_EXTERNAL_REF_LOADED"
            elif lap_num == 1:
                reason = "LAP_1_RECORDING_REF"
            elif self.prev_lap_status == "INVALID":
                reason = "PREV_LAP_INVALID"
            elif self.prev_lap_status == "PIT":
                reason = "PREV_LAP_WAS_PIT"
            else:
                reason = "WAITING_FOR_VALID_LAP"
            return {"available": False, "value": None, "reason": reason}

        ref_time = ref.get_time_at_distance(dist)
        if ref_time is None:
            return {"available": False, "value": None, "reason": "DISTANCE_OUT_OF_RANGE"}

        delta_val = round(curr_time - ref_time, 3)
        return {
            "available": True,
            "value": delta_val,
            "ref_lap": ref.lap_number if ref.source != "ALL_TIME_BEST" else None,
            "ref_total_time": round(ref.total_time, 3),
            "reason": None
        }
