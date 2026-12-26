import http.server, threading, os
FAR = os.environ.get('FAR', 'near: 110, small: 200, far: 600')  # дальность; полная: FAR='near: 260, small: 520, far: 1400', нужно больше памяти
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '../..'))
CDN = 'https://cdn.jsdelivr.net/npm/three@0.169.0/build/three.module.min.js'
def start(light=True):
    """Сервер игры. light=True уменьшает небо, тени и толпу: так кадры считаются и без видеокарты."""
    three = open(f'{ROOT}/node_modules/three/build/three.module.min.js', 'rb').read()
    def patch(p):
        if p in ('/', '/index.html'): return open(f'{ROOT}/index.html', encoding='utf8').read().replace(CDN, '/__three.js').encode(), 'text/html'
        if p == '/__three.js': return three, 'text/javascript'
        if light and p == '/js/main.js':  # заставка не нужна: без её небес и подробных голов хватает 6 ГБ памяти
            t = open(f'{ROOT}/js/main.js', encoding='utf8').read()
            if light != 'intro': t = t.replace('for (const _ of I.warm())', 'for (const _ of [])').replace('if (!mob && !I.fH', 'if (0 && !I.fH').replace('if (!mob && !(G.started', 'if (0 && !(G.started')
            return t.replace('if (opt.q < 2) q.small_tex = 1', 'q.small_tex = 1').encode(), 'text/javascript'
        if light and p == '/js/gfx.js':
            t = open(f'{ROOT}/js/gfx.js', encoding='utf8').read()
            for a, b in (('sky: 2560', 'sky: 768'), ('sky: 1280', 'sky: 512'), ('shadow: 4096', 'shadow: 2048'), ('sfar: 4096', 'sfar: 1024'), ('ms: 4', 'ms: 0'), ('peds: 28, cars: 14', 'peds: 8, cars: 6'), ('near: 260, small: 520, far: 1400', FAR), ('rain: 4200', 'rain: 2000')): t = t.replace(a, b)
            return t.encode(), 'text/javascript'
    class H(http.server.SimpleHTTPRequestHandler):
        def __init__(s, *a): super().__init__(*a, directory=ROOT)
        def log_message(s, *a): pass
        def do_GET(s):
            r = patch(s.path.split('?')[0])
            if not r: return super().do_GET()
            s.send_response(200); s.send_header('content-type', r[1]); s.send_header('content-length', str(len(r[0]))); s.end_headers(); s.wfile.write(r[0])
    srv = http.server.ThreadingHTTPServer(('127.0.0.1', 0), H); threading.Thread(target=srv.serve_forever, daemon=True).start(); return f'http://127.0.0.1:{srv.server_port}/'
def page(p, w, h, q, light=True):
    b = p.chromium.launch(args=['--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist', '--mute-audio', '--js-flags=--expose-gc'])
    g = b.new_page(viewport=dict(width=w, height=h)); g.set_default_timeout(560000); g.route('**/fonts.g*/**', lambda r: r.abort())
    g.add_init_script(f"window.__bot=1;localStorage.setItem('posadka35opt',JSON.stringify({{q:{q}}}))")
    g.on('pageerror', lambda e: print('ОШИБКА', str(e)[:600])); g.add_init_script("addEventListener('webglcontextlost',()=>console.warn('КОНТЕКСТ ПОТЕРЯН: не хватило памяти, уменьши W, H или FAR'),true)"); g.on('console', lambda m: 'КОНТЕКСТ' in m.text and print(m.text)); g.goto(start(light)); g.wait_for_function('window.ready', timeout=300000); return b, g
