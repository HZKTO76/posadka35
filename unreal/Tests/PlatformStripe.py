"""Deterministic pigment sections across the warning line using actual uncompressed PNGs.
Usage from unreal/: python3 -B Tests/PlatformStripe.py Saved/Platform
No engine or lighting. This is the CPU reference also checked by PlatformShader.
"""
from pathlib import Path
import sys

import numpy as np
from PIL import Image,ImageDraw,ImageFont
from PlatformShader import check,write,reference,textures,WET,FOOTPRINTS


POSITIONS=(47.34,58.81,59.18)


def encode(c):
    rgb=np.where(c<.0031308,c*12.92,1.055*np.power(c,1./2.4)-.055)
    return np.rint(rgb.clip(0.,1.)*255.).astype('u1')


def slice_at(x,maps):
    # The y-axis runs in from the nearest edge in mm. One cross-section
    # every 2 mm along the platform, with the exact reported x in the middle.
    y=np.arange(180,421,2)
    z=np.arange(-50,51,2)
    inward,along=np.meshgrid(y*.001,x+z*.001)
    width=np.full(inward.size,.002)
    result=[]
    for j,wet in enumerate(WET):
        points=np.column_stack([along.ravel(),inward.ravel(),width,np.full(len(width),1+4*j)])
        (rgb,n,rough),_,paint=reference(points.astype('f4'),maps)
        contours=np.column_stack((paint,rgb,rgb@[.2126,.7152,.0722],rough,n[:,2]))
        values=contours.reshape(len(z),len(y),-1)[len(z)//2]
        result.append((encode(rgb.reshape(len(z),len(y),3)),values))
    stack=np.stack([data for _,data in result])
    check(np.all(stack[:,:,0]==stack[0,:,0]),'rain changed pigment mask')
    check(np.all(np.diff(stack[:,:,[4,5]],axis=0)<0.),'weather trend at section')
    check(np.all(stack[:,[0,-1],0]==0.),'stripe wider than sample')
    return y,result


def footprint_sweep(folder,maps):
    # Hold mip 0, UV, vertex tone and camera samples constant to isolate the
    # AA kernel. A 2 mm grid covers the first 600 mm at 100 locations.
    x,y=np.meshgrid(np.arange(.5,150.,1.5),np.arange(.001,.600,.002))
    rows=[]
    base=None
    for width in FOOTPRINTS:
        points=np.column_stack([x.ravel(),y.ravel(),np.full(x.size,width),np.ones(x.size)])
        _,_,mask=reference(points.astype('f4'),maps)
        equivalent=mask.reshape(x.shape).sum(axis=0)*2.
        if base is None:
            base=equivalent.mean()
        ratio=equivalent.mean()/base
        check(.95<ratio<1.05,'stripe loses area at shallow angles')
        rows.append((width,x.shape[1],x.shape[0],equivalent.mean(),ratio))
        print('fwidth',width,'mean integrated width mm',round(equivalent.mean(),4))
    write(folder/'PlatformAA.csv','fwidth_m locations samples_per_location equivalent_mm fraction',rows)


def report(folder):
    maps=textures()
    image=Image.new('RGB',(1600,1150),'#0f1b26')
    draw=ImageDraw.Draw(image)
    def label(x,y,s,size=20,bold=False,color='#dbe7ed',anchor='lm'):
        face=ImageFont.truetype('DejaVuSans'+('-Bold' if bold else '')+'.ttf',size)
        draw.text((x,y),s,font=face,fill=color,anchor=anchor)
    label(36,43,'Харовская    /    Разметка у края платформы',32,True)
    label(1562,43,'NumPy  ·  PNG без сжатия GPU  ·  вне UE',19,True,'#98afc3','rm')
    label(36,87,'По горизонтали 240 мм отрезка поперёк полосы. Цвет материала без освещения. Пунктир отмечает место сечения.',21)
    rows=[]
    colors=('#aed9ff','#ffcd7b','#79e2bd')
    for i,(name,color) in enumerate(zip(('Сухо','Влажно','Дождь'),colors)):
        label(36,281+190*i,name,22,True,color)
        label(36,314+190*i,'W = '+str(WET[i]).replace('.',','),19,False,color)
    label(36,838,'Доля',21,True)
    label(36,866,'краски',21,True)
    label(36,978,'Яркость',21,True)
    label(36,1006,'линейная',18)
    csv='along_m wet from_edge_mm paint red green blue luma roughness nz'
    for i,x in enumerate(POSITIONS):
        y,patches=slice_at(x,maps)
        left=194+i*462
        right=left+420
        mask=patches[0][1][:,0]
        equivalent=mask.sum()*2.
        label(left,147,f'{x:.2f} м'.replace('.',','),25,True)
        label(right,147,f'Σ {equivalent:.1f} мм'.replace('.',','),22,True,'#ffda96','rm')
        for z,high in [(900,1.),(1045,.75)]:
            for k in (0,.5,1):
                draw.line((left,z-100*k,right,z-100*k),fill='#2c4355')
            label(left-5,z-100,str(high).replace('.',','),13,False,'#96b0c6','rm')
            label(left-5,z,'0',13,False,'#96b0c6','rm')
        def line(a,bottom,h,color):
            pts=[(left+420*(distance-180)/240.,bottom-100*v/h) for distance,v in zip(y,a)]
            draw.line(pts,fill=color,width=2)
        line(mask,900,1.,'#efeff0')
        for j,(rgb,values) in enumerate(patches):
            top=193+j*190
            image.paste(Image.fromarray(rgb).resize((420,177),Image.Resampling.BILINEAR),(left,top))
            for tick in range(left,right-8,19):
                draw.line((tick,top+88,tick+5,top+88),fill='#283742',width=1)
            line(values[:,4],1045,.75,colors[j])
            for distance,row in zip(y,values):
                rows.append([x,WET[j],int(distance),*np.round(row,7)])
        for mm in (180,240,300,360,420):
            label(left+420*(mm-180)/240.,1068,str(mm),16,False,'#bdd4df','mm')
        print('station',x,'equivalent pigment width mm',round(equivalent,3),
              'centre fraction',round(mask[len(mask)//2],4))
    label(36,1118,'Ось X  ·  расстояние от кромки в мм. Σ — интеграл доли краски по ширине. Шаг выборки и fwidth равны 2 мм.',20,False,'#aec4d0')
    folder.mkdir(exist_ok=True,parents=True)
    footprint_sweep(folder,maps)
    image.save(folder/'PlatformStripe.png')
    write(folder/'PlatformStripe.csv',csv,rows)


if __name__=='__main__':report(Path(sys.argv[1]))
