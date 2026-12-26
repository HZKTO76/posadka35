exec(open('/home/claude/osm_b.py').read().split("if __name__")[0])
Q=json.load(open('/home/claude/osm/real.json')); T=STRtree([b[1] for b in BP]); rd=json.load(open('/home/claude/osm/roads.json'))
W_=dict(M=8.4,S=6.6,D=4.8); L=[(LineString([rd['N'][a]]+m+[rd['N'][b]]),W_[t],n,i) for i,(a,b,m,t,n) in enumerate(rd['E'])]
for k,q in enumerate(Q['REAL']+list(Q['SITE'].values())):
    r=rect(q); l=[(r.intersection(BP[j][1]).area,j) for j in T.query(r)]; a,j=max(l) if l else (0,-1); g,rn,ri=min((x[0].distance(r)-x[1]/2,x[2],x[3]) for x in L)
    og=min(x[0].distance(BP[j][1])-x[1]/2 for x in L) if j>=0 else 9
    print(k,[round(v,1) for v in q[:5]],'IoU %.2f'%(a/(r.area+BP[j][1].area-a) if j>=0 else 0),'доля в OSM %.2f'%(a/r.area),'сдвиг',[round(BP[j][1].centroid.x-q[0],1),round(BP[j][1].centroid.y-q[1],1)] if j>=0 else '','дорога %.1f (в OSM %.1f)'%(g,og),rn,'<<<' if g<1 else '')
