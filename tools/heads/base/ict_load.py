# ICT-FaceKit (MIT) -> сетка Blender с shape keys: 100 форм лица и 53 мимики
import bpy,json,os,numpy as np
D='/home/claude/ict/repo/FaceXModel/'
def ob(f,faces=0):
    v=[];q=[];uv=[];qt=[]
    for l in open(f):
        if l.startswith('v '):v.append(l[2:].split()[:3])
        elif faces and l.startswith('vt '):uv.append(l[3:].split()[:2])
        elif faces and l.startswith('f '):p=[t.split('/') for t in l[2:].split()];q.append([int(t[0])-1 for t in p]);qt.append([int(t[1])-1 for t in p])
    v=np.array(v,np.float32);return (v,q,np.array(uv,np.float32),qt) if faces else v
if not os.path.exists('ict.npz'):
    N,q,uv,qt=ob(D+'generic_neutral_mesh.obj',1);J=json.load(open(D+'vertex_indices.json'));print(J.keys())
    idn=[ob(D+f'identity{i:03d}.obj')-N for i in range(100)];ex=[f[:-4] for f in sorted(os.listdir(D)) if f.endswith('.obj') and not f.startswith(('identity','generic'))];E=[ob(D+n+'.obj')-N for n in ex]
    Q=np.array([f if len(f)==4 else f+[-1]*(4-len(f)) for f in q],int);np.savez('ict.npz',N=N,Q=Q,ID=np.array(idn),E=np.array(E),en=np.array(ex));json.dump(J,open('ict_idx.json','w'))
Z=np.load('ict.npz');print({k:Z[k].shape for k in Z.files});N=Z['N'];print('размах см',N[:11248].min(0),N[:11248].max(0),'формы, СКО мм',(np.linalg.norm(Z['ID'][:,:9409],axis=2).mean(1)*10).round(2)[:12],(np.linalg.norm(Z['ID'][:,:9409],axis=2).mean(1)*10).round(2)[-3:])
