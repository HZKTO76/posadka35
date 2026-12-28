"""Из unreal/: python3 Tests/CordReplay.py Saved/Cord
Нужны reg/{TyreLoad,Street}.csv, sources/mesh из CordSource и matrix/open из CordCut.
Штатные колёса без внешнего импорта. P35M в локальных см до WPO.
"""
import csv
import hashlib
import os
from pathlib import Path
import subprocess
import sys
import tempfile
from collections import defaultdict

# Выбор из APosadkaMode::SelectCar (Stock) реализован HubTyre::Name, посадка из BeadRig.
# Берём оба из C++ проекта, чтобы не хранить копию каталога в Python.
PROFILES = r"""
#include "HubTyre.h"
#include "BeadRig.h"
#include <iostream>
int main() {
    std::cout<<"variant,car,corner,name,flange\n";
    for (int i=0; i<PosadkaLineup::Count; ++i) {
        BeadTest::Rig rig(i,1,0,BeadTest::Impact::Stock);
        for (int k=0; k<4; ++k)
            std::cout<<i<<','<<rig.D.Spec.Type<<','<<k<<','<<HubTyre::Name(i,k)
                     <<','<<rig.D.Tyres.Flange(k)<<'\n';
    }
}
"""


def check(ok, message):
    if not ok:
        raise ValueError(message)


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def profiles(out):
    binary = out / "profiles"
    subprocess.run([os.environ.get("CXX", "c++"), "-std=c++20", "-ITests", "-x", "c++",
                    "-", "-o", binary], input=PROFILES, text=True, check=True,
                   env={**os.environ, "TMPDIR": str(out.resolve())})
    data = subprocess.check_output([binary], text=True)
    (out / "profiles.csv").write_text(data)
    items = {(int(r["variant"]), int(r["corner"])): r for r in csv.DictReader(data.splitlines())}
    check(len(items) == 24 * 4, "Expected 24 cars with 4 tyres")
    return items


def run(root):
    out = root / "replay"
    out.mkdir(parents=True, exist_ok=True)
    fleet = profiles(out)
    source = root / "sources" / "mesh"
    exe = root / "matrix" / "open"
    before = {p["name"]: sha(source / (p["name"] + ".p35")) for p in fleet.values()}
    # Разные частоты запускаем независимо даже при полном совпадении входа.
    cache, groups = {}, defaultdict(dict)
    errors = []
    counts = defaultdict(int)
    used = defaultdict(set)
    with tempfile.TemporaryDirectory(dir=out) as folder, (out / "states.csv").open("w", newline="") as stream:
        report = csv.writer(stream, lineterminator="\n")
        report.writerow("suite,row,variant,car,corner,test,hz,sense,phase,name,flange,angle_rad,tear,cut,tris_before,tris_after,lip,cord,sha256,error".split(","))
        for suite, total in [("TyreLoad", 2880), ("Street", 288)]:
            with (root / "reg" / (suite + ".csv")).open() as f:
                records = list(csv.DictReader(f))
            check(len(records) == total, suite)
            for line, row in enumerate(records, 2):
                pair = int(row["variant"]), int(row["corner"])
                p = fleet[pair]
                name, hz = p["name"], row.get("hz", "")
                angle, tear = row["angle_rad"], row["tear"]
                active = int(float(tear) > 0)
                check(row.get("car", p["car"]) == p["car"], row)
                check(bool(int(row["mask"]) & (1 << pair[1])) == bool(active), row)
                key = (hz, name, angle, tear)
                if key not in cache:
                    cmd = [exe, source, folder, angle, tear, name]
                    result = subprocess.run(cmd, capture_output=True, text=True)
                    if result.returncode:
                        reason = result.stderr.strip()
                        error = f"{suite}:{line} {name} angle={angle} tear={tear} {reason}"
                        print(error, file=sys.stderr, flush=True)
                        errors.append(error)
                        report.writerow([suite, line, pair[0], p["car"], pair[1], row["test"], hz,
                                         row.get("sense", ""), row.get("phase", ""), name, p["flange"],
                                         angle, tear, "", "", "", "", "", "", reason])
                        continue
                    stats, = csv.DictReader(result.stdout.splitlines())
                    digest = sha(Path(folder) / (name + ".p35"))
                    check(stats["name"] == name and int(stats["side"]) == (1 if pair[1] % 2 else -1), stats)
                    check(int(stats["cut"]) == active and (digest != before[name]) == bool(active), stats)
                    check(all(int(stats[f]) == 0 for f in ("mixed","tiny","flipped","perpendicular","zero")), stats)
                    cache[key] = stats, digest
                stats, digest = cache[key]
                check(abs(float(stats["flange"]) - float(p["flange"])) < 1e-5, (p, stats))
                counts[suite, active] += 1
                used[suite, active].add(pair)
                if suite == "TyreLoad":
                    group = groups[pair, row["test"]]
                    check(hz not in group, row)
                    group[hz] = digest
                report.writerow([suite, line, pair[0], p["car"], pair[1], row["test"], hz,
                                 row.get("sense", ""), row.get("phase", ""), name, p["flange"], angle,
                                 tear, active, stats["tris_before"], stats["tris_after"], stats["lip"],
                                 stats["cord"], digest, ""])
    if errors:
        (out / "Report.txt").write_text(f"FAIL {len(errors)} / 3168\n" + "\n".join(errors) + "\n")
        raise SystemExit(1)
    check(len(groups) == 960, len(groups))
    for key, values in groups.items():
        check(set(values) == {"30","60","120"} and len(set(values.values())) == 1, (key, values))
    for active in (0,1):
        check(len(used["TyreLoad", active]) == 96 and len(used["Street", active]) == 48, used)
    message = [
        "python3 Tests/CordReplay.py " + str(root),
        f"P35M до WPO, штатных профилей {len(fleet)}, файлов {len(before)}, запусков CordCut {len(cache)}.",
        f"TyreLoad 2880 состояний, целых {counts['TyreLoad',0]}, разрывов {counts['TyreLoad',1]}.",
        "SHA-256 совпал во всех 960 тройках 30/60/120 Гц, обе проверки у всех 96 колёс.",
        f"Street 288 состояний, целых {counts['Street',0]}, разрывов {counts['Street',1]} на 48 колёсах.",
        "Для Street использованы обе фазы проезда, частотных троек в этом стенде нет.",
    ]
    (out / "Report.txt").write_text("\n".join(message) + "\n")
    print(*message, sep="\n")


if __name__ == "__main__":
    run(Path(sys.argv[1]) if len(sys.argv)>1 else Path("Saved/Cord"))
