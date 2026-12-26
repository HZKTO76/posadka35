import sys,json;A=sys.argv[1:];sys.path.insert(0,'/home/claude/game');exec(open('/home/claude/game/shot.py').read().split("if __name")[0]);import cv2,numpy as np
S=json.loads(A[0]);cols=int(A[1]);w,h=map(int,A[2].split('x'))
def f(pg):
    pg.wait_for_function('window.ready',timeout=200000);im=[]
    for s in S:pg.evaluate('a=>shot(...a)',s);pg.screenshot(path='/tmp/x.jpg',type='jpeg',quality=92,timeout=200000);im.append(cv2.imread('/tmp/x.jpg'))
    while len(im)%cols:im.append(im[0]*0)
    cv2.imwrite('/tmp/pv.jpg',np.vstack([np.hstack(im[i:i+cols]) for i in range(0,len(im),cols)]),[1,90])
run('prev.html',f,w,h)
