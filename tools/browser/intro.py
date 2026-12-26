"""Кадры заставки: python3 intro.py out.jpg 3:.5 47:.5   (номер плана 1–58 : доля от его длины)"""
import sys, base64
from playwright.sync_api import sync_playwright
from server import page
JS = """async([n,f])=>{const I=__I,g=__g,s=I.shots[n-1],t=s.a+(s.b-s.a)*f,R=g.render,dt=1/30;g.render=()=>{};for(let k=24;k>0;k--)if(t-k*dt>=s.a)I.update(t-k*dt,dt);g.render=R;I.update(t,.002);g.r.getContext().finish();return g.r.domElement.toDataURL('image/jpeg',.93)}"""
out = sys.argv[1]
with sync_playwright() as p:
    b, g = page(p, 960, 402, 2, 'intro'); g.evaluate("async()=>{await __I.cine?.()}")
    for v in sys.argv[2:]:
        n, f = v.split(':'); o = out.replace('.jpg', f'_{int(n):02d}.jpg'); open(o, 'wb').write(base64.b64decode(g.evaluate(JS, [int(n), float(f)]).split(',')[1])); print(o)
    b.close()
