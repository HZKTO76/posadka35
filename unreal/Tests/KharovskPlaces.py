"""Инвентаризация ориентиров в пределах существующего экспорта Харовска.

Из unreal/ после RestoreData: python3 -B Tests/KharovskPlaces.py Saved/Places
Карта строится командой python3 -B Tests/KharovskPlacesMap.py Saved/Places
© Участники OpenStreetMap, ODbL 1.0. Геометрия из k.osm и город имеют общий
источник. Здесь нет геодезической проверки, сведений о посещаемости или UE-кадров.
"""
import argparse
from collections import Counter
import csv
from dataclasses import dataclass
import hashlib
from itertools import permutations
import json
import math
from pathlib import Path
import re
import xml.etree.ElementTree as ET

import numpy as np

from KharovskScale import OSM, ROOT, DATA, calibration
from KharovskPoints import cell, walls
from NorthPlants import parts, check
from PitchSurvey import signed

SOURCE_SHA = '990e1a58f6671390cc20e60914fabaff854fbe6310b7fcffb81768f00ed1b252'
LICENSE = '© OpenStreetMap contributors · ODbL 1.0 · https://www.openstreetmap.org/copyright'
WALL_LIMIT = .10  # m, export consistency only. No shift, recentering or scale change.


@dataclass(frozen=True)
class Site:
    title: str                  # short editorial label, original OSM name recorded separately
    key: str                    # primary OSM geometry: n = node, w = way
    tag: str                    # required k=v on primary
    building: int = 0           # secondary OSM building enclosing node or within school grounds
    sign: int = 0               # verified game texture, not proof of real-world use
    poi: str = ''               # game navigation point, not building centre
    note: str = ''
    name_key: str = ''          # named station node distinct from building


GROUPS = {
    'Вокзал и транспорт': [
        Site('Вокзал Харовская', 'w730217439', 'building=train_station', sign=168,
             poi='вокзал', name_key='n8010056286', note='Имя у узла станции. Контур пассажирского здания отдельный.'),
        Site('Платформа · OSM 1131208679', 'w1131208679', 'railway=platform',
             note='Открытая линия OSM, номера платформы нет.'),
        Site('Платформа · OSM 1131208680', 'w1131208680', 'railway=platform',
             note='Открытая линия OSM, номера платформы нет.'),
        Site('Остановка у вокзала', 'n12571217804', 'public_transport=platform', poi='привокзал',
             note='Привокзальная точка игры не подтверждает посадочную площадку.'),
    ],
    'Площади, парки и памятники': [
        Site('Октябрьская площадь', 'w1454421051', 'place=square', poi='площадь',
             note='Контур площади, пешеходное покрытие имеет отдельную геометрию.'),
        Site('Парк Ленина', 'w1510555051', 'leisure=park'),
        Site('Комсомольский парк', 'n6542088528', 'leisure=park', note='Узел без границы.'),
        Site('Сквер у паровоза Кч4-276', 'w157912592', 'historic=memorial',
             note='Проверен центр памятника у Пушкина, 9. Название и граница сквера не установлены.'),
        Site('Мемориал воинам 1941–1945', 'n6541911991', 'historic=memorial',
             note='Узел без контура и размеров.'),
    ],
    'Культура и храм': [
        Site('«Мир» · кинотеатр, ДК?', 'w195423535', 'amenity=cinema', sign=144, poi='дк',
             note='В OSM кинотеатр. Культурно-досуговый центр — игровая вывеска. Проверить современное назначение.'),
        Site('Музей? Ленинградская, 7', 'w195418187', 'building=yes', sign=137,
             note='В OSM только здание и адрес. Назначение музея известно по игровой вывеске, требует внешней проверки.'),
        Site('Библиотека им. В. И. Белова', 'w195408556', 'amenity=library', sign=125),
        Site('Храм Серафима Саровского', 'n6531918690', 'amenity=place_of_worship', 287470431, poi='церковь',
             note='Точка храма внутри здания с общим тегом building=yes.'),
    ],
    'Образование': [
        Site('Школа им. В. Прокатова', 'w1454421068', 'amenity=school', 696640207, 172, 'школа',
             note='Контур территории школы, проверено вхождение здания школы.'),
        Site('Школа № 3', 'n6542993002', 'amenity=school', 215024929, 166),
        Site('Спортивная школа', 'n13808681403', 'amenity=school', 287469327),
        Site('Сокольский ЛПТ', 'w199461666', 'building=college'),
        Site('Центр внешкольной работы', 'w261826903', 'name=Центр внешкольной работы'),
        Site('Детский сад № 3', 'n2058694887', 'amenity=kindergarten', 195423541),
        Site('Детский сад № 4', 'n6540207421', 'amenity=kindergarten', 195408565),
        Site('Детский сад № 6', 'n6540266265', 'amenity=kindergarten', 261826909),
        Site('Детский сад № 7', 'n13808644694', 'amenity=kindergarten', 544291778),
    ],
    'Спорт и отдых': [
        Site('Футбольное поле', 'w232434576', 'sport=soccer', poi='стадион',
             note='Внешняя граница поля. Разметка и размеры ворот реконструированы.'),
        Site('Хоккейная площадка', 'w544288483', 'sport=ice_hockey'),
        Site('Спорткомплекс «Север»', 'n6542088530', 'leisure=sports_centre', 261827892, 122,
             note='Игровая табличка без названия.'),
        Site('Скейт-площадка', 'w1454421063', 'sport=skateboard'),
        Site('Площадка у поля, север', 'w1510555040', 'leisure=pitch', note='Вид спорта не указан.'),
        Site('Площадка у поля, юг', 'w1510555041', 'leisure=pitch', note='Вид спорта не указан.'),
        Site('Площадка у школы № 3', 'w1510555052', 'leisure=pitch', note='Вид спорта и принадлежность школе не указаны.'),
        Site('Детская площадка у площади', 'w1454421066', 'leisure=playground'),
    ],
    'Здоровье и социальная помощь': [
        Site('Районная больница', 'w696461031', 'amenity=hospital', sign=174, poi='црб',
             note='Граница территории, привязка корпусов и приёмного покоя не подтверждена.'),
        Site('Детский дом-интернат', 'n13808644696', 'amenity=social_facility', 287470809),
    ],
    'Городские службы': [
        Site('Администрация района', 'w195408566', 'amenity=townhall', sign=131, poi='админ'),
        Site('МО МВД', 'w261828194', 'amenity=police', sign=119, poi='полиция'),
        Site('Прокуратура', 'n6542088531', 'office=lawyer', 261827897, note='Имя узла при общем теге office=lawyer.'),
        Site('Межрайонная ИФНС № 7', 'w261828523', 'name=Межрайонная ИФНС № 7 по Вологодской области'),
        Site('Почта на Свободы', 'w261826906', 'amenity=post_office'),
        Site('Почта на Ленинградской', 'n6540266260', 'amenity=post_office', 261826904),
    ],
    'Гостиница, магазины и услуги': [
        Site('Гостиница на площади', 'w195408563', 'tourism=hotel', sign=111),
        Site('Сбербанк', 'w195408554', 'amenity=bank'),
        Site('«Магнит» на Советской', 'w117459546', 'shop=supermarket'),
        Site('«Пятёрочка» на Свободы', 'n11108771885', 'shop=supermarket', 287475739),
        Site('«Пятёрочка» у центра', 'n11108771884', 'shop=supermarket', 1047133439),
        Site('АЗС «Лукойл»', 'n3231662213', 'amenity=fuel', 544286181,
             note='Проверяется здание с узлом АЗС. Расстановка колонок и игровой маркер азс не подтверждены.'),
    ],
}

# Visual transcription of original in-game textures. Verify both material and placement.
SIGNS = {
    111: (12, 'f3890b7b6ca8dcde', 'Гостиница'),
    119: (13, '2b865ef056f1df77', 'Полиция'),
    122: (14, 'e175312155f64aa1', 'Спорткомплекс'),
    125: (15, 'bec797770c0aaef4', 'Библиотека'),
    131: (15, '215bb2bc61fa3c08', 'Администрация'),
    137: (16, 'c0aac30128018b6b', 'Краеведческий музей'),
    144: (18, 'b069070993ef84ef', 'Культурно-досуговый центр «Мир»'),
    166: (32, '534e95064cdcfe0d', 'Школа № 3'),
    168: (39, 'c6238e032d8d07f2', 'Харовская'),
    172: (59, 'e56c4c7a188ed3df', 'Школа'),
    174: (60, '45af86b8e97d913f', 'ЦРБ · Приёмный покой'),
}


def signs(world):
    materials = json.loads((DATA/'materials.json').read_bytes())
    found = {}
    for index in sorted({v[0] for v in SIGNS.values()}):
        tile = world['tiles'][index]
        name = tile['deco']
        check(name == f'detail_{index}', 'review sign tile '+name)
        for mi, vertices, faces in parts(DATA/'meshes'/(name+'.p35')):
            if mi not in SIGNS:
                continue
            j, ident, text = SIGNS[mi]
            base = materials[mi]['base']
            check(j == index and mi not in found and len(faces) == 2 and
                  base == 't_'+ident and (DATA/'textures'/(base+'.png')).is_file(), f'review sign MI{mi}')
            pos = vertices[np.unique(faces)].mean(0)+np.array(tile['center'])*.01
            found[mi] = (name, text, base, pos)
    check(found.keys() == SIGNS.keys(), 'missing game signage')
    return found


def tags(e):
    return {t.get('k'): t.get('v') for t in e.findall('tag')}


def link(e):
    return f"https://www.openstreetmap.org/{e.tag}/{e.get('id')}/history/{e.get('version')}"


def footprint_match(q, city, world):
    # Conservative: only an unambiguous 4-wall P35M parcel can pass this gate.
    if len(q) != 4:
        return None
    p = q.mean(0)
    candidates = [(i, b) for i, b in enumerate(city['B'])
                  if i not in city['X'] and math.dist(p, (b[1], -b[0])) < WALL_LIMIT]
    if len(candidates) != 1:
        return None
    i, b = candidates[0]
    tile = min((t for t in world['tiles'] if t['mesh']),
               key=lambda t: math.dist(p, np.array(t['center'][:2])*.01))
    try:
        section, mi, corners = walls(tile, b)
    except ValueError as err:
        if not str(err).startswith('missing walls '):
            raise
        return None
    delta = min(max(map(math.dist, q, order)) for order in permutations(corners))
    if delta <= WALL_LIMIT:
        return f"B{i} {tile['mesh']} section {section} MI{mi}", delta


def locate_landmarks(site, p, q, city, world):
    if site.key == 'w157912592':
        # The old B2381 was deliberately removed, so it cannot be used as a wall match.
        source = (ROOT/'Source/PosadkaBake/Private/P35KharovskLocomotive.h').read_text(encoding='utf-8')
        local = [float(re.search(rf'V\.Position\[{k}\]=float\(([\d.]+)\+', source)[1]) for k in (0, 1)]
        tile = world['tiles'][18]
        centre = (np.array(tile['center'][:2])+local)*.01
        check(tile['mesh'] == 'city_18' and math.dist(centre, [city['B'][2381][1], -city['B'][2381][0]]) < .001
              and math.dist(centre, p) < .05, 'review relocated Kch4')
        return 'центр', 'city_18 P35KharovskLocomotive.h', math.dist(centre, p), 'KharovskLocomotive.md'
    if site.key == 'w232434576':
        source = (ROOT/'Source/Posadka35/PosadkaPitch.h').read_text(encoding='utf-8')
        vertices = np.array(re.findall(r'\{(-?[\d.]+),(-?[\d.]+)\}', source), dtype=float)
        check(vertices.shape == q.shape == (26, 2), 'review pitch outline')
        delta = np.linalg.norm(vertices-q, axis=1).max()
        check(delta < 1.e-6, 'pitch registration changed')
        return 'граница', 'PosadkaPitch.h Outline', delta, 'Stadium.md'
    if site.key == 'w730217439':
        b = city['B'][2457]
        delta = math.dist(p, (b[1], -b[0]))
        check(delta < .05 and site.sign == 168, 'review station')
        return 'центр', 'B2457 osm.json + detail_39 MI168', delta, 'KharovskStation.md'
    return None


def save(out, name, rows):
    with (out/name).open('w', encoding='utf-8', newline='') as f:
        w = csv.DictWriter(f, list(rows[0]), lineterminator='\n')
        w.writeheader()
        w.writerows(rows)


def collect():
    check(hashlib.sha256(OSM.read_bytes()).hexdigest() == SOURCE_SHA, 'review dated place inventory for new k.osm')
    reg, coords, _, _, _, city, world = calibration()
    doc = ET.parse(OSM).getroot()
    elements = {e.tag[0]+e.get('id'): e for e in doc if e.tag in ('node', 'way')}
    positions = {v['id']: np.array(v['position'][:2])*.01 for v in world['poi']}
    labels = signs(world)
    rows, nodes = [], []

    def geometry(key, role, no):
        obj = elements[key]
        ids = [int(key[1:])] if key.startswith('n') else [int(n.get('ref')) for n in obj.findall('nd')]
        shape = 'узел' if len(ids) == 1 else 'линия'
        if len(ids) > 1 and ids[0] == ids[-1]:
            ids.pop()
            shape = 'контур'
        check(len(ids) == len(set(ids)) > 0, 'review duplicate nodes '+key)
        points = []
        for j, ref in enumerate(ids):
            node = elements[f'n{ref}']
            lat, lon = coords[ref]
            east, south = reg.original(lat, lon)
            points.append((south, -east))
            nodes.append(dict(id=no, role=role, source=key, order=j, node=ref, version=node.get('version'),
                              node_utc=node.get('timestamp'), node_url=link(node), lat=lat, lon=lon,
                              x_south_m=round(south, 6), y_west_m=round(-east, 6)))
        return obj, np.array(points), shape

    for group, sites in GROUPS.items():
        for site in sites:
            no = len(rows)+1
            element, q, shape = geometry(site.key, 'primary', no)
            p = q.mean(0)
            lat, lon = reg.geographic(*p)
            grid = cell(*p)
            t = tags(element)
            k, v = site.tag.split('=', 1)
            check(t.get(k) == v and grid != '-', 'review '+site.key)
            named = element
            if site.name_key:
                named, a, _ = geometry(site.name_key, 'name', no)
                check(tags(named).get('railway') == 'station' and math.dist(p, a[0]) < 50, 'station reference')
            building = None
            if site.building:
                building, bq, bshape = geometry(f'w{site.building}', 'building', no)
                check(bshape == 'контур' and 'building' in tags(building), 'building reference')
                inside = signed(q, bq) if shape == 'узел' else signed(bq, q)
                check(max(inside) < 0, 'invalid point / building association '+site.key)
            elif 'building' in t and 'historic' not in t:
                building, bq = element, q
            address = tags(building) if building is not None else t
            relation = locate_landmarks(site, p, q, city, world)
            if building is not None and relation is None:
                match = footprint_match(bq, city, world)
                if match:
                    relation = ('стены', *match, '')
            sign, text, base, sx, sy, sd = ('',)*6
            if site.sign:
                tile, text, base, pos = labels[site.sign]
                sign = f'{tile} MI{site.sign}'
                sx, sy = np.round(pos[:2], 4)
                sd = round(math.dist(p, pos[:2]), 4)
                check(sd < 80, f'review sign {sign}')
            poi_delta = round(math.dist(p, positions[site.poi]), 4) if site.poi else ''
            check(poi_delta == '' or poi_delta < 150, 'review POI '+site.key)
            if relation:
                status, proof, delta, report = relation
                delta = round(delta, 7)
            else:
                status = 'вывеска' if sign else 'маркер' if site.poi else 'проверить'
                proof, delta, report = '', '', ''
            if building is None:
                building_check = 'территория ЦРБ, проверить корпуса' if site.key == 'w696461031' else 'вне проверки зданий'
            else:
                building_check = '4 стены P35M' if status == 'стены' else 'контур здания UE не подтверждён'
            rows.append(dict(id=no, category=group, label=site.title, cell=grid, source=site.key,
                             osm_name=tags(named).get('name', ''), brand=t.get('brand', ''), tag=site.tag,
                             address=', '.join(address[a] for a in ('addr:street', 'addr:housenumber') if a in address),
                             lat=round(lat, 8), lon=round(lon, 8), x_south_m=round(p[0], 5), y_west_m=round(p[1], 5),
                             shape=shape, vertices=len(q), osm_utc=element.get('timestamp'), osm_url=link(element),
                             name_utc=named.get('timestamp'), name_url=link(named),
                             building_utc=building.get('timestamp') if building is not None else '',
                             building_url=link(building) if building is not None else '',
                             building_check=building_check, evidence=status, geometry=proof, geometry_delta_m=delta,
                             sign=sign, game_text=text, texture=base, sign_x_m=sx, sign_y_m=sy, sign_distance_m=sd,
                             game_poi=site.poi, poi_distance_m=poi_delta, report=report, limitations=site.note,
                             attribution=LICENSE))
    check(len(set(r['source'] for r in rows)) == len(rows), 'duplicate place')
    check(sum(bool(r['sign']) for r in rows) == len(SIGNS), 'unassigned sign')
    return rows, nodes


def main():
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument('output', type=Path)
    out = args.parse_args().output
    out.mkdir(exist_ok=True, parents=True)
    rows, nodes = collect()
    save(out, 'Places.csv', rows)
    save(out, 'PlaceNodes.csv', nodes)
    for field in ('category', 'cell', 'evidence', 'building_check'):
        print(field, dict(Counter(r[field] for r in rows)))
    print(len(rows), 'sites,', len(nodes), 'node references')


if __name__ == '__main__':
    main()
