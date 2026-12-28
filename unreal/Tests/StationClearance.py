"""Из unreal после KharovskStation.cpp и Porches.cpp. Вход — две пары Before/After.
Счёт пар треугольников CityWalls включает стыки путей с балластом и перрона с площадью.
"""
import argparse
from collections import Counter
from pathlib import Path

from CityLinks import write
from CityWalls import scan, gap
from KharovskScale import calibration
from KharovskPoints import sections
from KharovskStation import check


def compare(root, porches, doors=None):
    _, _, _, _, _, _, world = calibration()
    tiles = {t["mesh"]: t for t in world["tiles"] if t.get("mesh")}
    check(len(tiles)==221 and (porches/"city_96.p35").exists(), "expected porch and city exports")

    def contacts(folder):
        def read(tile):
            if tile["mesh"]=="city_39":
                return sections(tile, folder)
            patched = (porches/(tile["mesh"]+".p35")).exists()
            return sections(tile, porches if patched else None)
        return Counter((wall[:3], road[:3], a, b) for wall, road, a, b in scan(tiles, read))

    before, after = (contacts(root/name) for name in ("Before", "After"))
    axes = [[(x/100., y/100.) for x,y in line] for line in world["roads"]]
    check(sum(before.values())==2050 and len(axes)==299, "review baseline or road network")
    if doors:
        # The apron and the road graph must be identical to the version
        # immediately before joining the stairs. Only the footing changed.
        from StationRegression import nav
        nav(tiles, doors, porches)
        before = contacts(doors)
        check(sum((before-after).values())==4 and sum((after-before).values())==11,
              'unexpected stair contact count')
    results = []
    for label, changes in (("removed",before-after), ("added",after-before)):
        for wall, road, a, b in changes.elements():
            check(wall[0]==road[0]=="city_39", "change outside station footprint")
            distance, line = min((gap(a,b,p,q), i) for i,axis in enumerate(axes) for p,q in zip(axis,axis[1:]))
            if doors:
                check((wall[2],road[2])==(70,63) and line==46, 'unexpected stair contact')
            check(distance > (44.95 if doors else 60.), ("review clearance", line, distance))
            results.append((label,wall[2],road[2],*a,*b,line,distance))
    check(results and sum(after.values())==(2475 if doors else 2468),"review contact pair count")
    print("Changed pairs", len(results), "minimum distance to road axis in m", min(r[-1] for r in results))
    write(root/"Clearance.csv", "change edge_material base_material ax ay az bx by bz road gap_m", results)


if __name__=="__main__":
    cli=argparse.ArgumentParser()
    cli.add_argument("station",type=Path)
    cli.add_argument("porches_after",type=Path)
    cli.add_argument('--doors',type=Path,help='PR50 After, to measure the staircase change separately')
    args=cli.parse_args()
    compare(args.station,args.porches_after,args.doors)
