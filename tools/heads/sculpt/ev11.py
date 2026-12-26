# ошибка ориентиров и контуров с учётом лепки: та же проверка, что в решателе, форма = решение + лепка
import os,sys,json,numpy as np
os.environ['WARM']='/home/claude/hp/s5.npz';sys.argv=['solve.py','/tmp/xx.npz'];import io,contextlib
src=open('/home/claude/hp/solve.py').read().split("if __name__=='__main__':")[0].replace("def loss(it,ph,full=0):\n    D=(M1@p['D'])*FR*.01;","def loss(it,ph,full=0):\n    D=DX;")
assert 'D=DX' in src
g={'__name__':'ev'}
with contextlib.redirect_stdout(io.StringIO()):exec(src,g)
import tilt as Tl
R={}
for cn in('s5','s10'):
    S=np.load('/home/claude/hp/s11.npz');Cm=np.load(f'/home/claude/hp/{cn}.npz');g['cam']=lambda v,C=Cm:g['T'](C['cam_'+v]);g['geom']=lambda v,D_:g['T'](S['v_'+v]);g['DX']=g['T'](S['D'])
    with g['torch'].no_grad():_,tab,_=g['loss'](0,0,1)
    R[cn]=tab;print(cn,{v:(round(t['всего'],2),round(t['контур'],2),round(t['худшая'],1),t['где']) for v,t in tab.items()})
json.dump(R['s10'],open('/home/claude/hp/s11.json','w'),ensure_ascii=False,indent=1)
