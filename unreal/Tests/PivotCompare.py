"""Проверка отчёта PivotPaths по тем же герою, углу, знаку, частоте и разгону."""
import csv
from itertools import product
from math import isfinite
from pathlib import Path
from statistics import mean
import sys

ANGLES = (45, 90, 135, 180)
SAMPLES = set(product((0, 1), (30, 60, 120), (*ANGLES, *(-a for a in ANGLES)), (0, 1)))


def load(path):
    result = {}
    with Path(path).open(encoding="utf-8", newline="") as stream:
        for row in csv.DictReader(stream):
            key = tuple(int(row[name]) for name in ("utug", "hz", "angle_deg", "ramp"))
            if key in result or key not in SAMPLES:
                raise ValueError(f"Unexpected group {key} in {path}")
            record = {name: float(value) for name, value in row.items()}
            if not all(isfinite(v) for v in record.values()):
                raise ValueError(f"Non-finite values at {key}")
            if record["paths"] != 4 or record["frames"] != 4*key[1] or record["contacts"] < 2*key[1]:
                raise ValueError(f"Incomplete run at {key}")
            if record["low_mm"] < -.2 or record["high_mm"] > .2:
                raise ValueError(f"Floor contact at {key}")
            result[key] = record
    if result.keys() != SAMPLES:
        raise ValueError(f"Incomplete report {path}")
    return result


def compare(old, new):
    # Количество пар контакта меняется при перекате. Нельзя улучшать
    # результат, пропуская большую часть фазы опоры.
    if sum(r["contacts"] for r in new.values()) < .95*sum(r["contacts"] for r in old.values()):
        raise ValueError("Too many lost contacts")
    print("angle,ramp,old_cm_s,new_cm_s,old_peak_cm_s,new_peak_cm_s")
    for angle, ramp in product(ANGLES, (0, 1)):
        keys = [k for k in old if abs(k[2]) == angle and k[3] == ramp]
        avgs = [mean(d[k]["sole_cm_s"] for k in keys) for d in (old, new)]
        peaks = [max(d[k]["peak_cm_s"] for k in keys) for d in (old, new)]
        print(angle, ramp, *(f"{v:.3f}" for v in avgs+peaks), sep=",")
        if avgs[1] >= avgs[0] or peaks[1] > peaks[0]:
            raise ValueError(f"Slip increased at {angle} ramp={ramp}")
    for metric in ("sole_cm_s", "peak_cm_s", "knee_m_s", "boot_m_s", "boot_delta_v_m_s"):
        worse = sum(new[k][metric] > old[k][metric] for k in old)
        print(f"{metric} higher in {worse}/{len(old)} groups", file=sys.stderr)
        if max(r[metric] for r in new.values()) > max(r[metric] for r in old.values()):
            raise ValueError(f"Higher global maximum for {metric}")


if __name__ == "__main__":
    compare(load(sys.argv[1]), load(sys.argv[2]))
