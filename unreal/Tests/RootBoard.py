from pathlib import Path
import json
from PIL import Image, ImageDraw, ImageFont
p=Path('Saved/RootViews')
m=json.loads((p/'Test/manifest.json').read_bytes())
cols=('01track','02grass','03city','04street','05panel','06panel','08stream','09water')
report=['Берёза на стыке с газоном','Ель на беговой дорожке','Ствол посреди тротуара','Дерево на площадке у скамьи','Комель сквозь штакетник','Комель между штакетинами','Ствол в узком русле','Ствол у береговой линии']
img=Image.new('RGB',(760,1162),'#14222e')
pen=ImageDraw.Draw(img)
def lab(x,y,text,size=17,b=False,c='#eef4f6'):
 font=ImageFont.truetype('DejaVuSans'+('-Bold' if b else '')+'.ttf',size)
 pen.text((x,y),text,font=font,fill=c)
lab(22,14,'Харовск    /    Контакты у земли',24,True)
lab(23,51,'Blender Cycles    ·    4 spp    ·    P35M после шести переносов кустов',16,True,'#a7c8dc')
for i,k in enumerate(cols):
 r=m['views'][k]['contact']
 x,y=23+368*(i%2),91+249*(i//2)
 img.paste(Image.open(p/'Test'/(k+'.jpg')),(x,y))
 lab(x,y+196,'MI'+r['mi']+'    /    '+report[i],15,True,'#ffcb97')
 lab(x,y+218,'detail_'+r['tile']+'   ·   '+r['name']+'   ·   №'+r['instance']+'   ·   '+r['file'],14)
lab(23,1092,'Детали в пределах 20 м от стволов. Упрощённые материалы и вода. Без UE и ветра.',15,False,'#aed1e9')
lab(23,1120,'Положение деревьев по Sites.csv.  © Участники OpenStreetMap    ·    ODbL 1.0',15,False,'#aed1e9')
img.save(p/'RootContacts.jpg',quality=95,subsampling=0)
