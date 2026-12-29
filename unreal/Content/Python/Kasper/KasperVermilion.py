"""Small-scale lip relief and local skin response on Kasper's shared face atlas."""
import numpy as np

from KasperCloth import _smooth as ease
from KasperDermis import _spacing


def apply(xyz, rgb, n, packed):
    # Evaluate only the skin around the lips and nose. Coordinates are in mm,
    # upstream of the red portrait's lift. The inner lining has its own chart.
    x, y, z = np.moveaxis(xyz, -1, 0)
    r, c = np.nonzero((abs(x) < 32.) & (y > 1589.) & (y < 1636.) & (z > 145.))
    if not len(r):
        return
    x, y, z = xyz[r, c].T
    side = abs(x)
    u = y-1602.1-.002*x*x
    base = ease(29., 17., side)*ease(146., 156., z)
    lower = ease(1., -2., u)
    bow = 6.5+1.6*np.exp(-((side-5.8)/3.6)**2)
    height = (bow*(1.-lower)+lower*8.9)*(1.-.68*(side/27.)**2)
    lip = base*ease(height+1.6, height-1.3, abs(u))
    # Fan fine furrows towards the corners, with less relief near contact.
    dx = _spacing(xyz, r, c, 0, 1)
    dy = _spacing(xyz, r, c, 1, 0)
    s = x*(1.+.012*u)+.38*np.sin(.49*x+.17*u)+.11*np.sin(.71*u-.8*x)
    phase = 3.37*s+.83*np.sin(1.34*s)
    line = (.5+.5*np.cos(phase))**3
    fine = line*(.7+.26*np.sin(1.71*s-.53*u))*ease(0., 3., abs(u))
    fine *= ease(.82, .27, np.hypot(dx, dy))
    relief = np.zeros(xyz.shape[:2], dtype='f4')
    relief[r, c] = -.048*lip*fine
    for i, j, pitch, sign in ((0, 1, dx, -1.), (1, 0, dy, 1.)):
        slope = (relief[r+i, c+j]-relief[r-i, c-j])/(2.*pitch)
        n[r, c, i] += sign*lip*np.clip(slope, -.09, .09)
    # Keep the original variation in pigment and pores. Warm the lower lip
    # and the skin near the nostrils without baking a highlight into albedo.
    flush = ease(20., 8., side)*ease(164., 174., z)*ease(12., 4., abs(y-1623.))
    tint = (1.-lower[:, None])*[10., -6., -3.]+lower[:, None]*[18., -9., -4.]
    rgb[r, c] += lip[:, None]*(tint-9.*fine[:, None])+flush[:, None]*[5., -4., -2.]
    packed[r, c, 0] += lip*(8.*fine-7.-8.*lower)-3.*flush
