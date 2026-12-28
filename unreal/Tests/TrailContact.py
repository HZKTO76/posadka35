"""Replay alternate cut phases of the Niva MT under the final poses from ReleaseActor.

From unreal/ after check_torn_contact.sh with its printed folder and original inputs:
python3 -B Tests/TrailContact.py Saved/TornContact.XXXXXX Saved/FootprintCheck.XXXXXX/flex
This changes the cut angle and amount while keeping the measured wheel pose and
a fully unseated bead fixed. It is a geometry test, not another driving trace.
"""
import argparse
import csv
import math
from pathlib import Path
import subprocess
import sys
import tempfile

import numpy as np
from TornContact import mesh, run, tread_mask


def validate(file):
    vertices, faces = mesh(file)
    _, ids = np.unique(vertices[:, :3], axis=0, return_inverse=True)
    ids = ids.reshape(-1)
    mask = tread_mask(vertices, faces, ids)[ids]
    # A second classification by material and location catches future changes
    # in the exported casing, independent of the shader's radial threshold.
    tag = np.frombuffer(file.read_bytes(), np.uint8, 36*len(vertices), offset=24).reshape(-1, 36)[:, 35]
    expected = ((abs(vertices[:, 1]) < 8.45) & (tag == 255) &
                np.isin(np.round(vertices[:, 6], 3), [-12.88, -12.79, -12.75]))
    expected &= np.hypot(vertices[:, 0], vertices[:, 2]) > 25.
    if not np.array_equal(mask, expected):
        raise ValueError(f"Lug mask mismatch on {np.count_nonzero(mask != expected)} vertices")
    # Imported UVs may be stored at half precision in the render resource.
    vertices[:, 6] = vertices[:, 6].astype(np.float16)
    if not np.array_equal(tread_mask(vertices, faces, ids)[ids], mask):
        raise ValueError("Lug selection lost at half UV precision")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    parser.add_argument("flex", type=Path)
    args = parser.parse_args()
    with (args.folder/"poses.csv").open() as stream:
        last = {}
        for rec in csv.DictReader(stream):
            if int(rec["id"]) == 17:
                row = {k: float(v) for k, v in rec.items()}
                key = tuple(int(row[k]) for k in ("side", "wet", "camber"))
                if key not in last or row["tick"] > last[key]["tick"]:
                    last[key] = row
    if set(last) != {(s, w, c) for s in (-1, 1) for w in (0, 1) for c in (0, 10, 20)}:
        raise ValueError("Missing runs for Niva MT")
    writer = csv.writer(sys.stdout, lineterminator="\n")
    writer.writerow("side phase_deg tear steps old_min_mm new_min_mm added_local added_world wpo_mm".split())
    bad = []
    with tempfile.TemporaryDirectory(dir=args.folder) as tmp:
        for phase in range(-180, 180, 15):
            angle = math.radians(phase)
            for side, suffix in ((1, "r"), (-1, "l")):
                name = "stock_niva_trail_tyre_"+suffix
                for tear in (1., .5):
                    subprocess.run([str(args.folder/"Cord"), args.flex, tmp, str(angle), str(tear), name],
                                   check=True, stdout=subprocess.DEVNULL)
                    validate(Path(tmp)/(name+".p35"))
                    result = run(Path(tmp), last.values(), 17, side, angle=angle, tear=tear)
                    record = [side, phase, tear, result[2], *result[4:]]
                    writer.writerow(record)
                    if (result[2] != 6 or not result[4] < -4. <= result[5] <= -3. or
                            result[6] or result[7] or result[8] > 120.):
                        bad.append(record)
    if bad:
        raise ValueError(f"{len(bad)} failures, first two {bad[:2]}")


if __name__ == "__main__":
    main()
