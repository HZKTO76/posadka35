"""Verify original StreamPreview cameras, masks and bank changes before assembling the Cycles comparison."""
import argparse
import json
from pathlib import Path

from SpruceLight import draw_board
from StadiumPreview import digest,entries
from StreamPreview import BANK_CAMERAS


def board(root,subdir):
    folder=root/subdir
    labels={'Before':'ДО     /     Растения в русле и на путях',
            'After':'ПОСЛЕ     /     Перенос на сухой грунт'}
    views={'rail':'01    Железная дорога    /    Два куста на балласте',
           'lenina':'02    Улица Ленина    /    Берёза у воды',
           'birch':'03    Улица Ленина    /    Основание ствола у берега'}
    required={(39,'nature_0',18),(39,'nature_0',30),(40,'nature_0',34),(40,'nature_1',25),
              (40,'nature_5',10)}
    moves=entries(root/'BankMoves.csv')
    common=None
    locations={}
    for stage in labels:
        data=json.loads((folder/stage/'Manifest.json').read_bytes())
        site=root/'Before' if stage=='Before' else root
        prefix='old_' if stage=='Before' else 'new_'
        if data['views']!=json.loads(json.dumps({k:BANK_CAMERAS[k] for k in views})):
            raise ValueError('camera drift')
        if data['bank']!=digest(root/'BankMoves.csv') or data['shrubs']!=digest(site/'ShrubMoves.csv'):
            raise ValueError('wrong placement table')
        placement={k:data.pop(k) for k in ('sites','cells','moved')}
        if placement['sites']!=digest(site/'Sites.csv') or placement['cells']!=digest(site/'t_tree_cells.png'):
            raise ValueError('tree lookup mismatch')
        expected=[[*k,*(float(moves[k][prefix+a+'_cm'])*.01 for a in 'xyz')] for k in sorted(required)]
        if sorted(placement['moved'])!=expected:
            raise ValueError('missing or incorrect placements')
        locations[stage]=placement
        if common and common!=data:
            raise ValueError('unequal scene inputs')
        common=data
    # StreamPreview records both water source meshes. Both bank views use only the fitted one.
    common.update(placements=locations,stream='After')
    draw_board(folder,common,labels,views,'Ручей и железная дорога','BankSites.jpg',
               'Одинаковые камеры, вода и свет. Меняются позиции растений и связанная с ними подстилка.',
               'Игровые P35M и P35F. Положение деревьев и кустов процедурное.',grouped=True)


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('root',type=Path)
    cli.add_argument('--folder',default='Views')
    opt=cli.parse_args()
    board(opt.root,opt.folder)
