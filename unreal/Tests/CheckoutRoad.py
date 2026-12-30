"""№33. Из мотеля через Пустораменскую к ЦРБ. Проверка статической сцены,
Читырки, границ приёма и кинематического профиля. Из unreal/ как FairRoad.py.
python3 -B Tests/CheckoutRoad.py Content/PosadkaData Saved/Checkout --ground Saved/TrafficGround
Позиции в локальных метрах UE. Данные © участники OpenStreetMap, ODbL 1.0.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import numpy as np

from DawnRoad import HEADER, arrivals, checks, header_check, sites
from DitchRoute import distance
from FairRoad import profile, route
from GateRoute import table


def game_targets(out, stops, radius):
    # Не копируем правила выбора промежуточной цели в сам расчёт траектории.
    source = r"""
#include "PosadkaCheckoutRun.h"
#include <cassert>
#include <cstdio>
int main()
{
    const double r=PosadkaDawn::Road::Radius;
    for (int choice:{0,1,2,3})
    {
        PosadkaCheckout::Journey trip;
        trip.Choice=choice;
        for (;;)
        {
            const auto p=trip.Target();
            assert(trip.Range(p.X,p.Y)==0.);
            for (double k:{-1.,1.})
            {
                assert(trip.Range(p.X+k*(r-.01),p.Y)<r && trip.Range(p.X+k*(r+.01),p.Y)>r);
                assert(trip.Range(p.X,p.Y+k*(r-.01))<r && trip.Range(p.X,p.Y+k*(r+.01))>r);
            }
            std::printf("%d %d %.9f %.9f %.9f\n",choice,int(trip.Meeting()),p.X,p.Y,r);
            if (!trip.Meeting()) break;
            assert(!trip.Met);
            trip.Met=true;
        }
    }
}
"""
    with TemporaryDirectory(dir=out) as folder:
        binary = Path(folder)/"CheckTargets"
        subprocess.run([os.environ.get("CXX", "c++"), "-std=c++20", "-UNDEBUG", "-I", HEADER.parent,
                        "-x", "c++", "-", "-o", binary], input=source, text=True, check=True)
        data = subprocess.check_output([binary], text=True)
    paths = {i: [] for i in range(4)}
    for choice, meeting, x, y, value in np.fromstring(data, sep=" ").reshape(6, 5):
        assert value == radius
        name, = [key for key, (p, _) in stops.items() if np.linalg.norm(p-[x, y]) < 1.e-5]
        assert bool(meeting) == (name == "Lift")
        paths[int(choice)].append(name)
    assert paths == {0: ["Motel"], 1: ["Start"], 2: ["Lift", "Start"], 3: ["Lift", "Start"]}
    return paths


def motion(s, yaw, gear, halted):
    # Отдельно от физики машин. Кинематическая проба с нулём у каждого
    # переключения, боковым 2,1 м/с², разгоном 1,6 и торможением 2,8 м/с².
    ds = np.diff(s)
    curvature = np.abs(np.diff(np.unwrap(yaw)))/ds
    limit = np.minimum((np.where(gear < 0, 6., 50.)/3.6)**2, 2.1/np.maximum(1.e-9, curvature))
    v2 = np.minimum(np.r_[0., limit], np.r_[limit, 0.])
    v2[halted] = 0.
    for i in range(len(ds)-1, -1, -1):
        v2[i] = min(v2[i], v2[i+1]+5.6*ds[i])
    for i, length in enumerate(ds):
        v2[i+1] = min(v2[i+1], v2[i]+3.2*length)
    v = np.sqrt(v2)
    accel = np.diff(v2)/(2.*ds)
    assert accel.min() >= -2.80001 and accel.max() <= 1.60001
    assert (curvature*np.maximum(v2[1:], v2[:-1])).max() <= 2.10001
    assert np.all(v[:-1]+v[1:] > 0.)
    # Касание нуля в момент переключения передач и на встрече. Паузы на
    # действия игрока не считаем временем движения и не задаём дедлайном.
    time = np.r_[0., np.cumsum(2.*ds/(v[:-1]+v[1:]))]
    for hz in (30, 60, 120):
        # Проверяем каждый непрерывный участок с новой сеткой времени после
        # остановки. Так момент E не заменяется ближайшим пролётным кадром.
        for a, b in zip(halted, halted[1:]):
            t = np.r_[np.arange(time[a], time[b], 1./hz), time[b]]
            i = np.searchsorted(time, t, side="right").clip(a+1, b)-1
            dt = t-time[i]
            speed = v[i]+accel[i]*dt
            pos = s[i]+v[i]*dt+.5*accel[i]*dt*dt
            assert abs(pos[0]-s[a]) < 1.e-7 and abs(pos[-1]-s[b]) < 1.e-7
            assert abs(speed[0])+abs(speed[-1]) < 1.e-7 and speed.min() >= -1.e-7
            assert np.diff(pos).min() >= -1.e-7 and np.diff(pos).max() <= 50./(3.6*hz)+1.e-7
    return v*3.6, time[-1]


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("data", type=Path)
    cli.add_argument("out", type=Path)
    cli.add_argument("--ground", type=Path, required=True)
    args = cli.parse_args()
    data, out = args.data, args.out
    out.mkdir(exist_ok=True, parents=True)
    world = json.loads((data/"runtime/world.json").read_bytes())
    car = world["vehicles"][3]
    assert car["body"] == "torp" and "localOverride" not in car
    roads = [np.array(r)*.01 for r in world["roads"]]
    poi = {p["id"]: np.array(p["position"][:2])*.01 for p in world["poi"]}
    dawn = {name: (p, f) for name, p, f in sites(roads, poi)}
    radius = header_check(dawn)
    # Начало — у мотеля в направлении прибытия. На Пустораменской и у ЦРБ
    # смотрим в обратную сторону относительно рейса №28 из Харовска.
    stops = {key: (dawn[key][0], sign*dawn[key][1])
             for key, sign in [("Motel", 1), ("Lift", -1), ("Start", -1)]}
    paths = game_targets(out, stops, radius)
    parked, names = arrivals(data, roads, stops, radius)
    slots = parked.reshape(len(names), -1, 4)
    p = route(roads, poi, stops)
    xy, fw = p[:, :2], p[:, 2:]
    s = distance(xy)
    meet = np.linalg.norm(xy-stops["Lift"][0], axis=1).argmin()
    assert np.allclose(p[[0, meet, -1]], slots[:, 0], atol=1.e-6, rtol=0.)
    gear = np.where(np.sum(np.diff(xy, axis=0)*fw[:-1], axis=1) < 0., -1, 1)
    start, end = np.flatnonzero(np.diff(gear))+1
    assert 0 < start < end < meet
    # После сдачи назад остаётся ещё одна дуга до разворота на 180°.
    opposite = np.flatnonzero(np.linalg.norm(fw+fw[0], axis=1) < 1.e-7)[0]
    assert end < opposite < meet and np.all(gear[end:] == 1)
    assert np.allclose(fw[meet], -dawn["Lift"][1]) and np.allclose(fw[-1], -dawn["Start"][1])

    # Точки парковок считаем лишь один раз. Сначала проезд ВАЗ, затем все
    # варианты с отклонением центра и курса на трёх площадках.
    samples = np.vstack([p, slots[:, 1:].reshape(-1, 4)])
    z, gap, wheels = checks(data, world, args.ground, samples)
    n = len(p)
    for key, part in [("Fair", slice(0, meet+1)), ("Ward", slice(meet, n))]:
        profile(key, p[part], z[part], gap[part], wheels[part])
    yaw = np.arctan2(fw[:, 1], fw[:, 0])
    step = np.abs(np.diff(wheels[:n], axis=0)).max(axis=0)*1000.
    assert np.all(step < 80.)
    for row, center, ids in zip(names, (0, meet, n-1), np.split(np.arange(n, len(samples)), 3)):
        row.extend([len(ids)+1, round(gap[np.r_[center, ids]].min(), 4)])
    table(out/"checkout-stops.csv", "stop road x_m y_m yaw_rad axis_m other_road_m parked_poses building_gap_m", names)

    speeds, rows = {}, []
    for choice in (1, 2, 3):
        stop = "Lift" in paths[choice]
        halts = [0, start, end] + ([meet] if stop else []) + [n-1]
        speed, duration = motion(s, yaw, gear, halts)
        assert np.array_equal(np.flatnonzero(speed == 0.), halts)
        assert (speed[meet] == 0.) == stop
        speeds[choice] = speed
        rows.append([choice, ("direct", "roma", "convoy")[choice-1], int(stop),
                     *np.round([s[meet], s[-1]-s[meet], s[-1], s[end]-s[start]], 3),
                     round(speed[meet], 2), round(duration, 3), n, 4*n, round(gap[:n].min(), 4),
                     *np.round(step, 2)])
    assert np.array_equal(speeds[2], speeds[3])
    table(out/"checkout-road.csv", "choice departure meet_required to_lift_m after_lift_m total_m reverse_m "
          "lift_kph moving_s poses contacts building_gap_m max_fl_mm max_fr_mm max_rl_mm max_rr_mm", rows)

    # Уплотнённая линия хранит все отсчёты разворота и существенных поворотов.
    keep = np.unique(np.r_[0:opposite+1, opposite:n:32, meet, n-1,
                          np.flatnonzero(np.abs(np.diff(np.unwrap(yaw))) > .02)])
    trace = [[*np.round([s[i], *xy[i], z[i, 0], yaw[i]], 6), gear[i] if i < n-1 else 0,
              round(speeds[1][i], 2), round(speeds[2][i], 2)] for i in keep]
    table(out/"checkout-path.csv", "arc_m x_m y_m z_m yaw_rad gear direct_kph meeting_kph", trace)
    print(f"CheckoutRoad: {s[-1]:.3f} m, meeting {s[meet]:.3f} m, reverse {s[end]-s[start]:.3f} m, "
          f"minimum building gap {gap[:n].min():.3f} m, wheel steps mm {np.round(step, 2)}")
    draw(out/"checkout-road.svg", roads, xy, s, meet, start, end, opposite)


def draw(file, roads, xy, s, meet, reverse, forward, opposite):
    # Север вверху. Локальные +X — юг, +Y — запад. Врезка того же азимута.
    base, pale, white = "#09141e", "#adc1d3", "#eef4f9"
    gold, mint, muted = "#ffc46d", "#72ebcb", "#355266"
    svg = ['<svg xmlns="http://www.w3.org/2000/svg" width="1200" height="710" viewBox="0 0 1200 710">',
           '<title>Выезд до полудня. ВАЗ-2114 из мотеля в Харовск</title>',
           '<defs><clipPath id="area"><rect y="92" width="1200" height="342"/></clipPath></defs>',
           f'<rect width="1200" height="710" fill="{base}"/>',
           '<g font-family="DejaVu Sans, sans-serif" stroke-linejoin="round" stroke-linecap="round">']

    def text(x, y, words, size=16, color=white, bold=False):
        svg.append(f'<text x="{x}" y="{y}" font-size="{size}" fill="{color}" '
                   f'font-weight="{700 if bold else 400}">{words}</text>')

    def box(x, y, w, h, color=base):
        svg.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="6" fill="{color}"/>')

    def project(p, zoom=False):
        delta = np.asarray(p)-xy[0]
        offset, scale = ((116, 277), 15.) if zoom else ((84, 174), .36)
        return offset+scale*np.stack([-delta[..., 1], delta[..., 0]], axis=-1)

    def line(points, color, width, zoom=False):
        path = " ".join("%.1f,%.1f" % tuple(p) for p in project(points, zoom))
        svg.append(f'<polyline points="{path}" fill="none" stroke="{color}" stroke-width="{width}"/>')

    def marker(p, color, zoom=False):
        x, y = project(p, zoom)
        radius = 4 if zoom else 8
        svg.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{radius}" fill="{color}" stroke="{base}" stroke-width="2"/>')

    def arrow(i, color):
        x, y = project(xy[i])
        a, b = project(xy[i+1])-project(xy[i-1])
        angle = np.degrees(np.arctan2(b, a))
        svg.append(f'<path d="M-7-7L6 0-7 7" transform="translate({x:.1f} {y:.1f}) rotate({angle:.1f})" '
                   f'stroke="{color}" stroke-width="3" fill="none"/>')

    def length(value):
        return f"{value/1000:.3f}".replace(".", ",")+" км"

    text(34, 44, "33     Выезд до полудня", 30, bold=True)
    text(35, 73, "Дорога домой    /    ВАЗ-2114    /    Царёв и Утюг", 17, pale)
    text(901, 51, "Общий путь", 17, pale)
    text(1022, 54, length(s[-1]), 24, white, True)
    svg.append('<g clip-path="url(#area)"><rect y="92" width="1200" height="342" fill="#162837"/>')
    for road in roads:
        line(road, "#32495b", 2)
    for a, b, color in [(0, meet, gold), (meet, len(xy)-1, mint)]:
        points = np.vstack([xy[a:b:10], xy[b]])
        line(points, base, 9)
        line(points, color, 4.5)
    for i in [1300, 3000, 4700, 6260, 8430, 11000, 12800, 14470, 15270]:
        arrow(i, gold if i < meet else mint)
    for i, x, y, w, label, color in [(0, 40, 111, 204, "Мотель «Старлет»", gold),
                                     (meet, 326, 146, 222, "Пустораменская", gold),
                                     (-1, 887, 321, 200, "Харовск   /   ЦРБ", mint)]:
        u, v = project(xy[i])
        svg.append(f'<path d="M{u:.1f} {v:.1f} V{y+18}" stroke="{color}" stroke-width="1.5"/>')
        marker(xy[i], color)
        box(x, y, w, 37)
        text(x+15, y+25, label, 17, color, True)
    text(636, 131, "↑ С", 17, white, True)
    svg.append(f'<path d="M688 125v7h180v-7" fill="none" stroke="{white}" stroke-width="2"/>')
    text(751, 120, "500 м", 15, pale)
    box(35, 238, 297, 174)
    for a, b, color in [(0, reverse, white), (reverse, forward, gold), (forward, opposite, mint)]:
        line(xy[a:b+1], color, 4, True)
    for i, color in [(0, white), (opposite, mint)]:
        marker(xy[i], color, True)
    text(155, 271, "Разворот", 17, white, True)
    text(155, 303, "Задний ход", 15, gold)
    text(155, 330, f"{s[forward]-s[reverse]:.2f} м".replace(".", ","), 21, gold, True)
    text(155, 381, "Курс изменён на 180°", 14, mint)
    svg.append('</g>')
    text(34, 472, length(s[meet])+"   /   До места встречи", 19, gold, True)
    text(483, 472, length(s[-1]-s[meet])+"   /   От встречи до ЦРБ", 19, mint, True)
    for j, (title, row1, row2) in enumerate([
            ("1    Оставить сумку", "Проехать мимо встречи.", "Встать у больницы и нажать E."),
            ("2    Довериться Роме", "Передать сумку у дороги по E.", "Продолжить путь к больнице."),
            ("3    Вывести гостей", "Дождаться колонны и нажать E.", "Нужен открытый выход в мотеле.")]):
        x = 34+384*j
        box(x, 498, 362, 112, "#122432")
        text(x+17, 529, title, 18, white, True)
        text(x+17, 561, row1, 16, pale)
        text(x+17, 587, row2, 16, pale)
    text(34, 649, "Расчётная линия по дорогам проекта и геометрии P35M. Проверена без движущегося трафика и без запуска UE.", 16, pale)
    text(34, 678, "Мотель и место встречи вымышлены. Картографические данные © участники OpenStreetMap, ODbL 1.0.", 14, pale)
    svg.append('</g></svg>')
    file.write_text("\n".join(svg)+"\n", encoding="utf-8")



if __name__ == "__main__":
    main()
