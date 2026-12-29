"""Comb the free lengths of Kasper's eyebrow ribbons in head space."""
import numpy as np
from KasperGroom import _unit
from KasperStance import _smooth


def fit(head, layer):
    ids = layer['strand_ids'].astype('i8')
    if not np.array_equal(ids, np.flatnonzero(head['hair']['brow']['length'] > 0)):
        raise ValueError('Expected the authored Kasper brow guides')
    strips = layer['positions'].astype(float).reshape(-1, 3, 2, 3)
    centre = strips.mean(2)
    # Work in mm. Adjacent guides bend towards a common direction,
    # with an irregular spacing and a few paler fine hairs between them.
    x, y = centre[:, 0, :2].T*1000.
    side, x = np.sign(x), abs(x)
    nasal = _smooth(30., 13., x)
    crest = np.exp(-((x-35.)/8.)**2)
    phase = 1.65*x+.8*np.sin(.73*x+side)+1.4*side
    across = y-1666.-.16*(x-16.)
    wave = np.sin(phase+.53*across)
    pale = .5+.5*np.cos(phase-.65*across)
    scatter = ((ids*7687+13) % 18617)/18617.-.5
    rise = (.93*nasal+(.21*side-.19)*crest+.39*wave+.45*scatter)
    # Fan the lowest tufts over the lifted lashes at the corneal apex.
    rise += _smooth(1667., 1664., y)*np.exp(-((x-27.)/7.)**2)
    bend = np.zeros_like(centre)
    bend[:, :, 1] = rise[:, None]*[0., .57, 1.]
    bend[:, :, 0] = (-side*.31*np.sin(phase))[:, None]*[0., .38, 1.]
    # Follow the forward curvature of the brow ridge on the rising hairs.
    low = _smooth(1666., 1663., centre[:, -1, 1]*1000.)
    bend[:, :, 2] = (.20+.45*low+.86*np.maximum(rise, 0.))[:, None]*[0., .72, 1.]
    # Keep the short outer hairs and the fine ends substantial enough
    # for the existing two triangles per segment.
    fine = (.08+.32*pale+.16*scatter)*_smooth(47., 36., x)
    narrow = fine[:, None]*[0., 1., .66]
    pos = strips+.001*bend[:, :, None]-(strips-centre[:, :, None])*narrow[:, :, None, None]
    normals = layer['normals'].astype(float).reshape(pos.shape)
    along = np.gradient(pos.mean(2), axis=1)
    direction = _unit(np.cross(pos[:, :, 1]-pos[:, :, 0], along))
    normals[:, 1:] = _unit(.70*normals[:, 1:]+.30*direction[:, 1:, None])
    rgba = layer['colors'].astype(float).reshape(-1, 3, 2, 4)
    tint = (.12+.26*pale+.13*nasal+.16*scatter)[:, None]*[0., .8, 1.]
    rgba[:, :, :, :3] *= 1.+tint[:, :, None, None]*[.85, 1., 1.14]
    return dict(layer, positions=pos.reshape(-1, 3).astype('f4'),
                normals=normals.reshape(-1, 3).astype('f4'),
                colors=np.rint(rgba).reshape(-1, 4).astype('u1'))
