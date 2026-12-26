import json,numpy as np
CN=np.array([0,7.9,.6]);W_,H_=1296,972
def Rm(r):
    cx,sx_,cy,sy,cz,sz=np.cos(r[0]),np.sin(r[0]),np.cos(r[1]),np.sin(r[1]),np.cos(r[2]),np.sin(r[2]);return np.array([[cz,-sz,0],[sz,cz,0],[0,0,1]])@np.array([[1,0,0],[0,cx,-sx_],[0,sx_,cx]])@np.array([[cy,0,sy],[0,1,0],[-sy,0,cy]])
def cam():return json.load(open('/home/claude/assets/people/hero_fit.json'))['cam']
def proj(V,c):
    p=(V-CN)@Rm(c[:3]).T+np.array([c[3],c[4],0]);z=c[5]-p[:,2];return np.stack([W_/2+c[6]*p[:,0]/z,H_/2-c[6]*p[:,1]/z],1)
