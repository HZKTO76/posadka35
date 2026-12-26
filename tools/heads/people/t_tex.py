from cine import *
o,V0,V,M,info=person('hero');tb=dict(o['mac'])
hd=lambda n:((V[JT[n+'____tail']]@M[4][0].T+M[4][1]).mean(0)*1000)
o['_mo']=(hd('oris05')+hd('oris01'))/2;o['_ch']=np.array([0,hd('jaw')[1]+3,0]);o['_jw']=60
parts,rest=body(V,V,[],o['skin'],o,M);p=parts[0];print(p.img.shape,p.nrm.shape,p.alpha.shape)
np.savez_compressed('/tmp/hskin.npz',img=(p.img*255).astype(np.uint8),al=(p.alpha*255).astype(np.uint8))
im=(p.img[...,::-1]*255).astype(np.uint8);H,W=im.shape[:2];cv2.imwrite('/tmp/hsk.jpg',im[int(.15*H):int(.88*H),int(.62*W):])
a=cv2.imread(A+'textures/skin_young_caucasian_male2_bare.jpg');a2=cv2.imread(A+'textures/skin_young_caucasian_male_bare.jpg');print(a.shape);a=cv2.resize(a,(W,H));a2=cv2.resize(a2,(W,H))
cv2.imwrite('/tmp/hsk.jpg',np.hstack([q[int(.15*H):int(.88*H),int(.62*W):] for q in(im,a,a2)]))
