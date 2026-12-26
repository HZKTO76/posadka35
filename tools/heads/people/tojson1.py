# .bin (gzip) -> открытый .json: одна запись на строку — заголовок, затем массивы целых чисел в порядке чтения
import sys,gzip,glob,json,os,numpy as np
S='/home/claude/game/site/ppl/'
for f in [S+d+n+'.bin' for d in('','s/') for n in sys.argv[1].split(',')]:
    b=np.frombuffer(gzip.decompress(open(f,'rb').read()),np.uint8);hl=int.from_bytes(b[:4].tobytes(),'little');h=json.loads(b[4:4+hl].tobytes());o=4+hl;n=h['n'];out=[]
    def by(c,s=0):
        global o;a=b[o:o+c];o+=c;out.append((a.astype(np.int8) if s else a).tolist())
    def p16(c,z=1):
        global o;a=b[o:o+c].astype(np.int64)|b[o+c:o+2*c].astype(np.int64)<<8;o+=2*c
        out.append((np.where(a&1,-((a+1)>>1),a>>1) if z else a).tolist())
    for _ in range(5):p16(n)
    for _ in range(7):by(n)
    by(n);p16(n,0)
    for _ in range(3):by(n,1)
    for c in h['l']:p16(c)
    if h.get('fur'):
        m,t=h['fur']
        for _ in range(10):p16(m)
        p16(t)
    assert o==len(b),(f,o,len(b))
    d=lambda x:json.dumps(x,separators=(',',':'),ensure_ascii=False)
    open(f[:-3]+'json','w').write('['+',\n'.join([d(h)]+[d(x) for x in out])+']')
for d in (S,S+'s/'):
    r=[open(x,'rb').read() for x in glob.glob(d+'*.json')];print(d,len(r),sum(map(len,r)),sum(len(gzip.compress(x,6)) for x in r))
