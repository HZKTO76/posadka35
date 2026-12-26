# ошибка ориентиров и контуров с учётом лепки: та же проверка, что в решателе, форма = решение + лепка
import os,sys,json,numpy as np
os.environ['WARM']='/home/claude/hp/s5.npz';sys.argv=['solve.py','/tmp/xx.npz'];import io,contextlib
src=open('/home/claude/hp/solve.py').read().split("if __name__=='__main__':")[0].replace("def loss(it,ph,full=0):\n    D=(M1@p['D'])*FR*.01;","def loss(it,ph,full=0):\n    D=DX;")
assert 'D=DX' in src
g={'__name__':'ev'}
with contextlib.redirect_stdout(io.StringIO()):exec(src,g)
import tilt as Tl
d=np.load('/home/claude/hp/lep9.npz')['d']
S5=np.load('/home/claude/hp/s5.npz');D5=S5['D'];R={};g['cam']=lambda v:g['T'](S5['cam_'+v]);g['ADD']=0
for nm,D in(('было',D5),('стало',D5+d)):
    q_=(D-D5).astype(np.float32);g['geom']=lambda v,D_,q_=q_:g['T'](S5['v_'+v]+q_)
    g['DX']=g['T'](D.astype(np.float32))
    with g['torch'].no_grad():_,tab,_=g['loss'](0,0,1)
    R[nm]=tab;print(nm,{v:(round(t['всего'],2),round(t['контур'],2),round(t['худшая'],1),t['где']) for v,t in tab.items()})
json.dump(R['стало'],open('/home/claude/hp/s7.json','w'),ensure_ascii=False,indent=1)
