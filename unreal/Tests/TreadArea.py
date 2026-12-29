"""Orthographic area of the union of the P35M triangles below a reference plane.

Coordinates in cm, returned area in cm². A grid cell counts only once,
even when an unseated tyre folds onto itself. No image or renderer input.
"""
import numpy as np


def projected_area(xyz, faces, depth_mm, pitch_mm):
    if pitch_mm<=0. or not np.isfinite(xyz).all():
        raise ValueError('invalid sampling grid or coordinates')
    # Work in grid units, sampling at cell centres in the road basis.
    p = xyz*(10./pitch_mm)
    surface = p[faces]
    level = -depth_mm/pitch_mm
    triangles = surface[surface[:,:,2].min(axis=1)<level]
    if not len(triangles):
        return 0.
    origin = np.floor(triangles[:,:,:2].min(axis=(0,1)))
    triangles[:,:,:2] -= origin
    high = np.ceil(triangles[:,:,:2].max(axis=(0,1))).astype(int)
    covered = np.zeros(high,dtype=bool)
    for tri in triangles:
        a,b,c = tri
        u,v = b-a,c-a
        determinant = u[0]*v[1]-u[1]*v[0]
        if abs(determinant)<1.e-12:
            continue
        i,j = np.floor(tri[:,:2].min(axis=0)).astype(int)
        h,k = np.ceil(tri[:,:2].max(axis=0)).astype(int)
        x = np.arange(i,h)[:,None]+.5-a[0]
        y = np.arange(j,k)[None,:]+.5-a[1]
        s = (x*v[1]-y*v[0])/determinant
        t = (y*u[0]-x*u[1])/determinant
        covered[i:h,j:k] |= (s>=0.) & (t>=0.) & (s+t<=1.) & (a[2]+s*u[2]+t*v[2]<level)
    return np.count_nonzero(covered)*(pitch_mm/10.)**2


if __name__=='__main__':
    # One square cm, with the upper half above the threshold. Reversed
    # winding, overlapping layers and a vertical face add no area.
    square = np.array([[0.,0.,-.3],[1.,0.,-.3],[1.,1.,-.1],[0.,1.,-.1],[1.,0.,.2]])
    triangles = np.array([[0,1,2],[2,3,0],[2,1,0],[0,1,4]])
    for pitch in (1.,.5,.25):
        assert np.isclose(projected_area(square,triangles,2.,pitch),.5)
        assert np.isclose(projected_area(square,triangles,0.,pitch),1.)
        assert projected_area(square,triangles,4.,pitch)==0.
