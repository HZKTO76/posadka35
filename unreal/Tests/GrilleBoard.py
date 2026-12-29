"""Compare StationPreview --id steel-a / steel-b. Run from unreal/ with Pillow."""
import argparse
import hashlib
import json
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path('Saved/StationVisual')


def render(mode,close,root=ROOT,cab_delta=None):
    first,last,counts,captions = {
        'Cab': ('Before','After',{'city_18':cab_delta},
                ('Форма кабины до доработки','Окна, стенки и крыша кабины')),
        'Platform': ('Before','After',{'city_39':2620},('Разметка над поверхностью','Бетонные плиты и полоса по бетону')),
        'Truss': ('WiresNew','TrussNew',{'detail_39':14700},('Сплошная балка','Решётчатая ферма и опоры подвески')),
        'Station': ('StationBase','StationFinish',{'city_39':30692,'detail_39':60484},
                    ('Исходная станция','Перрон, пути и контактная сеть')),
        'Forecourt': ('Before','Stairs',{'city_39':336,'detail_39':2760},('Прежний марш','Ступени с насечками и поручни')),
        'Awning': ('AwningBefore','AwningAfter',{'city_39':1976},('Плоский козырёк','Фальцы, опорный узел и подкосы')),
        'TownFront': ('TownBase','AwningAfter',{'city_39':5208,'detail_39':2760},('Прежний вход со стороны города','Крыльцо, входная группа и кровля')),
        'TownDoor': ('DoorBefore','DoorAfter',{'city_39':2896},('Одиночное поле остекления','Створки, скобы и фрамуга')),
        'West': ('WestBefore','WestAfter',{'city_39':0},('Грунт и асфальт на одной высоте','Исправленная кромка площадки')),
        'Ballast': ('GravelOld','GravelNew',{'city_39':0,'city_40':0},('Грунт на насыпи','Колотый щебень')),
        'StationStone': ('GravelOld','GravelNew',{'city_39':0},('Грунт между шпалами','Колотый щебень')),
        'SouthTrack': ('Low','Grade',{'city_40':30,'detail_40':20448},('Путь до выравнивания','Профиль поверх насыпи')),
        'SouthPosts': ('Before','Posts',{'detail_40':0},('Просвет над склоном','Стойка заглублена в грунт')),
        'SouthEnd': ('EndBefore','EndPosts',{'detail_40':0},('Зазор в основании','Полная опора по четырём углам')),
        'Wires': ('WiresOld','WiresNew',{'detail_39':14880},('Рамы над путями','Контактная сеть и изоляторы')),
        'Rail': ('OldRail','NewRail',{'city_39':28072,'detail_39':9856},('Прямые стенки','Шейка, подошва и клеммы')),
        'Sleeper': ('TiesOld','TiesNew',{'detail_39':21048},('Открытые торцы','Торцы, фаски и опора на балласт')),
        'Mir': ('Before','After',{'detail_18':370},('50 мм внутри козырька','Корпус, опоры и зазоры по 6 мм')),
        'Sever': ('Before','After',{'detail_14':666},
                   ('Вывеска у цоколя','Крепление между окнами')),
        'Precision': ('grid-1','grid-5',{'city_18':0},
                      ('Контрольная сетка 5 мм','Выбранный шаг 0,3125 мм')),
        'Kch4': ('kch-before','kch-finish',{'city_18':31666},
                 ('Исходная геометрия Кч4-276','Котёл, сцепка и ходовая часть')),
        'C3': ('train-before','train-complete',{'city_18':31518,'detail_18':-864},
               ('Дом и смещённый памятник','Кч4-276 на контуре из карты')),
        'Locomotive': ('train-before','train-after',{'city_18':-148,'detail_18':-864},
                      ('Дом на месте памятника','Паровоз на отмеченном контуре')),
        'Steps': ('steps-before','steps-finish',{'city_39':64,'detail_39':2520},
                  ('Щели между ступенями и крутой спуск','Стыки ступеней, опоры и плавный поручень')),
        'Doors': ('door-before','door-final',{'city_39':5796},
                  ('Единое остекление и одна ручка','Две створки, четыре стекла и парные скобы')),
        'Grilles': ('steel-a','steel-b',{'detail_39':3120},
                    ('Платформа и исходные окна','Стальные решётки в пяти проёмах')),
        'Transoms': ('steel-b','sash',{'city_39':374},
                     ('Три плоские перекладины','Объёмная фрамуга и нижняя перекладина')),
        'Combined': ('steel-a','sash',{'city_39':374,'detail_39':3120},
                     ('Исходные окна','Переплёты 11 окон и пять стальных решёток')),
    }[mode]
    if close:
        folders = {'steel-a':'windows-old','steel-b':'windows-intermediate','sash':'windows-new'}
        first,last = folders[first],folders[last]
    output = root/mode
    output.mkdir(exist_ok=True)
    folders = [root/name for name in (first,last)]
    left,right = [json.loads((d/'manifest.json').read_bytes()) for d in folders]
    for k in left.keys() | right.keys():
        if k not in ('meshes','triangles') and left[k]!=right[k]:
            raise ValueError(('render changed',k))
    if mode in ('Ballast','StationStone'):
        expected={key:hashlib.sha256((Path('Content/Python/Ballast')/('Ballast'+key+'.png')).read_bytes()).hexdigest()
                  for key in ('Base','Normal')}
        for mesh in counts:
            if right['meshes'][mesh]!=dict(left['meshes'][mesh],ballast_maps=expected):
                raise ValueError(('only material maps should change',mesh))
    if mode=='Cab':
        baseline='b00075cfc0474a496c142838ca60a2d9fd66db21501dfb7943c5f196bda79dff'
        if left['meshes']['city_18']['sha256']!=baseline:
            raise ValueError('expected the full precision Kch4 mechanism')
        if set(left['views'])!={'roof','window','monument','gardens'}:
            raise ValueError('expected four cabin cameras')
    changed = {k for k in left['meshes'] if left['meshes'][k]!=right['meshes'][k]}
    if left['meshes'].keys()!=right['meshes'].keys() or changed!=set(counts):
        raise ValueError(('unexpected mesh changes',changed))
    if right['triangles']-left['triangles']!=sum(counts.values()):
        raise ValueError('incorrect triangle count')
    for name,n in counts.items():
        if right['meshes'][name]['triangles']-left['meshes'][name]['triangles']!=n:
            raise ValueError(('incorrect triangle count',name))
    data = {k:v for k,v in left.items() if k!='meshes'}
    for label,source in (('before',left),('after',right)):
        data[label] = {name:source['meshes'][name] for name in counts}
    if mode=='Forecourt':
        # Share the same camera run with the door pass. Keep only the approach angles here.
        data['views']={k:v for k,v in left['views'].items() if k in ('steps39','flange','grip','stop','edge39')}
        if len(data['views'])!=5:raise ValueError('expected five approach views')
    data['triangles_after'] = right['triangles']
    w = left['width']
    labels = {'square':'Общий вид сквера', 'head_on':'Со стороны передней сцепки',
              'overhead':'Вид сверху  ·  ширина 48 м', 'pushkina':'Вид сбоку',
              'roof':'Свес крыши и стенки кабины', 'window':'Окно машиниста',
              'monument':'Вид со стороны сцепки', 'gardens':'Сквер у дома № 9',
              'deck':'Кромка у пути', 'fascia':'Торец и поперечный шов',
              'line':'Вдоль перрона', 'edge':'Общий вид со стороны путей',
              'square39':'Вид со стороны путей','passenger':'Вдоль платформы','tiebeam':'Ригель и подвеска',
              'stone':'У торца шпалы','slope':'Крутой откос','railgrade':'Южный путь','along':'В сторону станции','across':'С берега ручья',
              'dip':'Боковой вид','toe':'Щебень у воды','lowrail':'Профиль насыпи','timber':'Торец шпалы',
              'bankpost':'У ручья','nearpost':'Основание у ручья','southpost':'Последняя рама',
              'suspension':'Подвеска над путями','shedrings':'Изолятор и зажимы','concourse':'Со стороны путей',
              'shoe':'Прижим у подкладки','web':'Шейка рельса','cross':'Путь у платформы','seats':'Опора рельса',
              'end':'Поперечный срез', 'trackbed':'Продольный вид',
              'mir':'Главный вход', 'lip':'Сопряжение с козырьком',
              'sever':'Фасад со двора', 'svobody':'Улица Свободы   /   точка B',
              'door':'Крышка дымовой коробки','case':'Котёл и буферная балка',
              'driving':'Колёсные пары и тяги',
              'chain':'Цепь и крепление','clamp':'Прижим крышки',
              'stairs':'Вход с перрона', 'rail':'Правый поручень', 'tread':'Нижние ступени',
              'left_door':'Левый вход  ·  D1', 'right_door':'Правый вход  ·  D2',
              'pull':'Скобы левого входа', 'entry':'Центральный вход',
              'grille':'Окно W4 в группе из трёх',
              'wing':'Правое крыло  ·  W10 и W11',
              'facade':'Общий вид  ·  камера по снимку 2013 года',
              'central':'Центральная часть  ·  W6',
              'right_wing':'Правое крыло  ·  W10 и W11'}
    labels.update(steps39='Со стороны площади',flange='Опора у нижней ступени',grip='Изгиб поручня',
                  stop='С точки ожидания автобуса',edge39='Боковые грани ступеней',westedge='У торца здания',
                  westpaving='Угол покрытия',lane39='С Архангельской',cityentry='Со стороны города',
                  citydoor='Городской вход')
    labels.update(pull39='Дверные скобы',jamb39='Откос и петля',lintel39='Фрамуга над дверями',
                  under39='Со стороны крыльца',post39='Основание стойки',awning39='Настил козырька')
    for key in data['views']:
        desc = labels[key]
        h = left['views'][key].get('height',round(w*9/16))
        panel = Image.new('RGB',(w*2+78,h+218),'#101920')
        draw = ImageDraw.Draw(panel)

        def text(x,y,title,size,color='#e1ebed',bold=False,anchor='lm'):
            font = ImageFont.truetype('DejaVuSans'+('-Bold' if bold else '')+'.ttf',size)
            draw.text((x,y),title,font=font,fill=color,anchor=anchor)
        heading = 'Харовск   /   Пушкина, 9   /   Кч4-276' if mode in ('Locomotive','Kch4','C3','Cab') else 'Станция Харовская  /  Фасад со стороны путей'
        if mode=='Awning':
            heading = 'Харовская   /   Козырёк и опоры'
        if mode=='TownFront':
            heading = 'Харовская   /   Городской фасад'
        if mode=='TownDoor':
            heading = 'Харовская   /   Городской вход'
        if mode=='Forecourt':
            heading = 'Харовская   /   Крыльцо со стороны города'
        if mode=='West':
            heading = 'Харовская   /   Асфальт у вокзала'
        if mode=='Platform':
            heading = 'Харовская   /   Пассажирская платформа'
        if mode=='Truss':
            heading = 'Харовская   /   Стальные фермы'
        if mode=='Station':
            heading = 'Станция Харовская   /   Сравнение пяти этапов'
        if mode in ('Ballast','StationStone'):
            heading = 'Харовская   /   Щебень на путях'
        if mode=='SouthTrack':
            heading = 'Харовская   /   Пути над ручьём'
        if mode in ('SouthPosts','SouthEnd'):
            heading = 'Харовская   /   Опоры на южном участке'
        if mode=='Wires':
            heading = 'Харовская   /   Контактная сеть'
        if mode=='Rail':
            heading = 'Харовская   /   Профиль пути'
        if mode=='Sleeper':
            heading = 'Харовская   /   Шпалы у вокзала'
        if mode=='Mir':
            heading = 'Харовск   /   Энергетиков, 11   /   «Мир»'
        if mode=='Sever':
            heading = 'Харовск   /   Спорткомплекс «Север»'
        if mode=='Precision':
            heading = 'Кч4-276   /   Округление координат P35M'
        text(28,44,heading,35,bold=True)
        text(panel.width-28,44,desc,29,'#97d3d4',anchor='rm')
        draw.line((28,85,panel.width-28,85),fill='#324f60',width=2)
        for i,(folder,caption) in enumerate(zip(folders,captions)):
            prefix = ('P = 1','P = 5') if mode=='Precision' else ('ДО','ПОСЛЕ')
            label = prefix[i]+'    /    '+caption
            image = Image.open(folder/(key+('.jpg' if mode=='Cab' else '.png'))).convert('RGB')
            if image.size!=(w,h):
                raise ValueError('inconsistent size')
            digest = hashlib.sha256(image.tobytes()).hexdigest()
            control = data['views'][key]
            if digest==control.get('before_rgb'):
                raise ValueError('no visible change')
            control[('before_rgb','after_rgb')[i]] = digest
            x = 28+i*(w+22)
            text(x,127,label,27,('#ffc688','#85e1cd')[i],True)
            panel.paste(image,(x,162))
        footer = ('Расчётная сетка   /   Без измерения Nanite Auto' if mode=='Precision'
                  else 'P35M из проекта   /   Одинаковые камеры и свет')
        text(28,h+191,'Blender 4.3.2 Cycles   /   '+footer+'   /   Вне UE',22)
        text(panel.width-28,h+191,'© Участники OpenStreetMap  ·  ODbL 1.0',21,'#afc1d6',anchor='rm')
        panel.save(output/(key+'.jpg'),quality=94,subsampling=0)
    (output/('Close.json' if close else 'Pairs.json')).write_text(json.dumps(data,indent=2,ensure_ascii=False)+'\n',encoding='utf-8')


if __name__=='__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--mode',choices=('Platform','Forecourt','TownDoor','Awning','TownFront','West','Ballast','StationStone','SouthTrack','SouthPosts','SouthEnd','Truss','Station','Wires','Rail','Sleeper','Mir','Sever','Cab','Grilles','Transoms','Combined','Doors','Steps','Locomotive','Kch4','C3','Precision'),default='Grilles')
    cli.add_argument('--close',action='store_true',help='use the windows-* views')
    cli.add_argument('--root',type=Path,default=ROOT)
    cli.add_argument('--cab-delta',type=int,help='expected city_18 triangle increase for Cab')
    args = cli.parse_args()
    if args.mode=='Cab' and (not args.cab_delta or args.close):
        cli.error('--mode Cab needs --cab-delta and four full views')
    render(args.mode,args.close,args.root,args.cab_delta)
