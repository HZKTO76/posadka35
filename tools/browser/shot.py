"""Кадры игры: python3 shot.py out.jpg "x,z,поворот,час,погода" …   (погода: clear cloud rain snow fog storm)
Пример: python3 shot.py dk.jpg "60,-226,-1.2,13,clear" "449,40,.4,23,rain"
Переменные: W, H, Q (пресет 0–3). Нужно: npm i; pip install playwright; playwright install chromium"""
import sys, os, base64
from playwright.sync_api import sync_playwright
from server import page
out, views = sys.argv[1], sys.argv[2:]; W, H, Q = (int(os.environ.get(k, d)) for k, d in (('W', 800), ('H', 450), ('Q', 2)))
INIT = """async()=>{const w=t=>new Promise(r=>setTimeout(r,t));document.querySelectorAll('#menu button')[0].click();await w(500);document.getElementById('skip')?.click();await w(1500);const G=__G;G.off_ev=1;G.police.off=1;G.noRender=1;for(let i=0;i<30;i++){__input(1/30);G.update(1/30);if(i%5===0)await w(0)}}"""
JS = """async ([x,z,a,h,wx])=>{x=+x;z=+z;a=+a;const G=__G,g=__g,WD=await import('./js/world.js'),w=t=>new Promise(r=>setTimeout(r,t));G.setHour(+h);G.setWx(wx,1);if(G.pl.car)G.pl.leave(1);const p=G.spotNear(x,z,.6,2);G.pl.stand(p.x,p.z,a);G.noRender=1;for(let i=0;i<75;i++){__input(1/30);G.update(1/30);if(i%5===0)await w(0)}G.noRender=0;const C=g.cam,y=WD.height(p.x,p.z)+1.7;C.position.set(p.x,y,p.z);C.lookAt(p.x+Math.sin(a)*20,y,p.z+Math.cos(a)*20);C.fov=58;C.updateProjectionMatrix();C.updateMatrixWorld();const R=G.pl.h.root,v=R.visible,cam=G.camera;R.visible=false;G.camera=()=>{};g.track(.016,1);for(let i=0;i<2;i++){G.frame(.016,.016);g.r.getContext().finish();await w(60)}G.frame(.016,.016);const u=document.querySelector('canvas').toDataURL('image/jpeg',.92);G.camera=cam;R.visible=v;G.noRender=1;return u}"""
with sync_playwright() as p:
    b, g = page(p, W, H, Q); g.evaluate(INIT)
    for i, v in enumerate(views):
        f = out if len(views) == 1 else out.replace('.jpg', f'_{i + 1}.jpg'); open(f, 'wb').write(base64.b64decode(g.evaluate(JS, v.split(',')).split(',')[1])); print(f, v)
    b.close()
