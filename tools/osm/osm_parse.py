import xml.etree.ElementTree as ET,json,collections,sys
t=ET.parse('/home/claude/osm/k.osm').getroot(); N={n.get('id'):(float(n.get('lat')),float(n.get('lon')),{k.get('k'):k.get('v') for k in n.findall('tag')}) for n in t.findall('node')}
W=[]
for w in t.findall('way'): W.append((w.get('id'),[q.get('ref') for q in w.findall('nd')],{k.get('k'):k.get('v') for k in w.findall('tag')}))
R=[(r.get('id'),[(m.get('type'),m.get('ref'),m.get('role')) for m in r.findall('member')],{k.get('k'):k.get('v') for k in r.findall('tag')}) for r in t.findall('relation')]
json.dump(dict(N=N,W=W,R=R),open('/home/claude/osm/k.json','w'),ensure_ascii=False)
print('узлов',len(N),'линий',len(W),'отн',len(R)); c=collections.Counter()
for _,_,g in W:
    for k in ('highway','building','railway','waterway','natural','landuse','barrier','leisure','man_made','bridge'): 
        if k in g: c[k+'='+g[k]]+=1
print(c.most_common(90)); print(t.find('bounds').attrib)
