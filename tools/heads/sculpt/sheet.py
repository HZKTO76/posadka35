# лист сверки: фото, рендер той же камерой в свете снимка, наложение 50 %, ошибка в % от расстояния между зрачками
import cv2,numpy as np,json,sys,subprocess,os
from PIL import Image,ImageDraw,ImageFont
BX=dict(cve=(250,90,560,500),kur=(60,0,360,400),mur=(110,0,370,315),kus=(620,120,985,590),ruk=(0,60,235,425),div=(0,110,210,380),noc=(110,60,400,385),mas=(95,90,425,445),ada=(110,165,345,460),tig=(430,60,800,600));vs=sys.argv[2].split(',') if len(sys.argv)>2 else list(BX)
E=json.load(open(os.environ.get('ERRJ','/home/claude/hp/s5.json')));os.chdir('/home/claude/like');env=dict(os.environ,REF='hero4.json',SP='28',HH='620');jb=[f"ph:{v}:{','.join(map(str,BX[v]))}:sh" for v in vs]
if '-n' not in sys.argv:subprocess.run(['python3','cinelook.py','hero']+jb,env=env,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
W=330;R=[];ft=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf',22)
for v in vs:
    b=BX[v];I=cv2.imread(f"/tmp/cl_ph_{v}_{'-'.join(map(str,b))}_sh.png",-1);a=I[...,3:].astype(np.float32)/255;P=cv2.resize(cv2.imread(f'hr/im_{v}.png')[b[1]:b[3],b[0]:b[2]],(I.shape[1],I.shape[0]),interpolation=cv2.INTER_CUBIC);I=(I[...,:3]*a+np.array([120,114,110])*(1-a)).astype(np.uint8);H=440;f=lambda q:(lambda z:(lambda p:cv2.copyMakeBorder(z[:,max(0,-p):max(0,-p)+W],0,0,max(0,p),W-min(W,z.shape[1])-max(0,p),cv2.BORDER_CONSTANT,value=(46,42,40)))((W-z.shape[1])//2))(cv2.resize(q,(int(q.shape[1]*H/q.shape[0]),H),interpolation=cv2.INTER_AREA))
    c=np.vstack([f(P),f(I),f(cv2.addWeighted(P,.5,I,.5,0))]);im=Image.fromarray(c[...,::-1]);d=ImageDraw.Draw(im);t=f"{E[v]['всего']:.1f} %".replace('.',',');d.rectangle([0,H*2,96,H*2+32],fill=(20,20,20));d.text((8,H*2+3),t,font=ft,fill=(255,255,255));R.append(np.array(im)[...,::-1])
k=5
for i in range(0,len(R),k):cv2.imwrite(sys.argv[1]+f'_{i//k+1}.jpg',np.hstack(R[i:i+k]),[1,84])
