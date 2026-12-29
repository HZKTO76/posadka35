"""Local portrait corrections for the kros witness in the original metre-based P35H.

Distances inside the modelling field are artistic offsets in millimetres.
Evaluate on unique cage samples, before generating the brow and lash roots.
"""
import numpy as np

from KasperHead import _normals


def ramp(a, b, x):
    t = np.clip((x-a)/(b-a), 0., 1.)
    return t*t*(3.-2.*t)


def bell(t):
    return np.exp(-t*t)


def sculpt(head):
    ids = head['source_vertex']
    unique, first = np.unique(ids, return_index=True)
    if not np.array_equal(unique, np.arange(len(first))):
        raise ValueError('Unexpected witness face layout')
    original = head['positions'][first].astype(float)
    p = original*1000.
    x, y, z = p.T
    side = np.tanh((x+1.)/10.)
    a = np.abs(x+1.)
    front = ramp(76., 140., z)
    skin = ramp(1530., 1550., y)*ramp(1698., 1680., y)
    # The corners ride up further than the centre of the mouth. The cheek
    # rises above the fold and the jaw retains a quiet, closed-lip silhouette.
    corner = bell((a-32.)/15.)*bell((y-1602.)/14.)*front
    lips = bell((a/25.)**2)*bell((y-1599.)/12.)*front
    cheek = bell((a-43.)/21.)*bell((y-1623.)/21.)*front
    path = 20.+.79*(1620.-y)-.008*(1620.-y)**2
    fold = bell((a-path)/4.7)*bell((y-1610.)/16.)*front
    dimple = bell((a-35.)/6.)*bell((y-1607.-side)/6.)*front
    pad = bell((a-23.)/20.)*bell((y-1563.)/20.)*ramp(83., 130., z)
    chin = bell(x/21.)*bell((y-1557.)/19.)*front
    sulcus = bell((y-1580.)/6.)*bell(a/20.)*front
    # Round the lateral tip of the nose without displacing the central
    # landmark used to distinguish this actor from the other protagonist.
    nose = ramp(151., 171., z)*bell((y-1627.)/12.)*ramp(2., 11., a)
    wing = bell((a-15.)/7.)*bell((y-1621.)/6.)*ramp(153., 168., z)
    brow = bell((a-33.)/24.)*bell((y-1678.)/11.)*front
    temple = bell((a-64.)/16.)*bell((y-1641.)/36.)*ramp(47., 104., z)
    # Keep the profile of the pinna but bring the outer edge closer to the head.
    ear = ramp(68., 85., a)*ramp(106., 59., z)*ramp(1588., 1610., y)*ramp(1670., 1643., y)
    dx = side*(2.9*corner+2.6*cheek+1.35*nose+.85*wing+2.2*pad+1.2*temple-5.2*ear)
    dy = (4.6+.79*side)*corner + 2.*cheek - .19*(y-1599.)*lips - 1.8*chin - 2.15*brow
    # Slightly turn the nostril rims down, leaving the tip and bridge alone.
    dy -= 1.65*wing
    dz = 3.15*cheek - 1.44*fold - 1.12*dimple - 1.1*corner + 2.6*chin - 2.2*sulcus + 1.15*nose + .9*brow

    # Leave the blink folds, nostril landmark, collar and upper scalp intact.
    guard = 1.-ramp(11., 17., a)*ramp(56., 47., a)*ramp(13., 7., abs(y-1659.))
    offset = np.column_stack((dx, dy, dz))*(skin*guard)[:, None]
    offset[np.linalg.norm(offset, axis=1) < .005] = 0.
    result = (original+offset*.001).astype('f4')
    faces = ids[head['triangles']]
    quads = faces.reshape(-1, 6)[:, [0, 1, 2, 5]]
    def areas(points):
        a, b, c = points[faces].transpose(1, 0, 2)
        return np.cross(b-a, c-a)
    if (np.sum(areas(original)*areas(result.astype(float)), axis=1) <= 0.).any():
        raise ValueError('Witness sculpt reversed a face')
    dirty = np.zeros(len(first), bool)
    dirty[quads[np.any(offset[quads] != 0., axis=(1, 2))]] = True
    normals = head['normals'].copy()
    normals[dirty[ids]] = _normals(result.astype(float), quads)[ids[dirty[ids]]]
    return dict(head, positions=result[ids], normals=normals)


def complexion(head, diffuse):
    """Modulate the existing linear vertex tint without altering the source atlases."""
    x, y, z = head['positions'].astype(float).T*1000.
    a = abs(x+1.)
    front = ramp(78., 130., z)
    cheek = bell((a-40.)/24.)*bell((y-1626.)/23.)*front
    tip = bell((y-1626.)/13.)*ramp(153., 175., z)
    lips = bell((a/27.)**2)*bell((y-1599.-.005*a*a)/6.5)*front
    shadow = bell((a-30.)/20.)*bell((y-1649.)/7.)*front
    beard = ramp(1602., 1570., y)*ramp(1538., 1557., y)*front
    colour = (1.-.13*shadow[:, None])*(1.-.12*beard[:, None])*diffuse
    colour *= 1.-(cheek+.8*tip)[:, None]*[.008, .092, .079]-lips[:, None]*[.04, .175, .13]
    return colour


def lip_seal(head, closed, jaw):
    """Separate overlapping lip interiors along the witness's own jaw morph.

    The lip rims roll through one another near the corners when smiling.
    Blend the *relative* motion about the midpoint of the two rims, so
    correcting the corners does not drag the whole mouth down. Only use
    the jaw target as a local direction. The chin and teeth stay in place.
    """
    ids = head['source_vertex']
    first = np.unique(ids, return_index=True)[1]
    raw = head['positions'][first].astype(float)*1000.
    direction = jaw['positions'][first].astype(float)*1000.-raw
    x, y, z = raw.T
    strength = (.041+.139*ramp(16., 37., abs(x)))/.28
    region = ramp(25., 9., abs(y-1601.))*ramp(112., 139., z)*ramp(51., 35., abs(x))
    move = (direction+[0., 4.5, 3.])*(region*strength)[:, None]
    if np.linalg.norm(move, axis=1).max() > 2.2:
        raise ValueError('Unexpected lip displacement')
    tri = ids[head['triangles']]
    q = tri.reshape(-1, 6)[:, [0, 1, 2, 5]]
    # Keep a closed smile. Compress the separated rims towards the
    # curved contact line, without flattening the volume of either lip.
    fitted_xyz = raw+move
    a, b, c = fitted_xyz.T
    gap = b-(1597.7+.0065*a*a+.032*a)
    squeeze = .66*ramp(32., 27., abs(a))*ramp(125., 138., c)
    fitted_xyz[:, 1] -= gap*squeeze*bell(gap/2.15)
    result = (fitted_xyz*.001).astype('f4')
    touched = np.any(result != head['positions'][first], axis=1)
    dirty = np.zeros(len(first), bool)
    dirty[q[touched[q].any(1)]] = True
    if not np.array_equal(head['positions'][first[dirty]], closed['positions'][first[dirty]]):
        raise ValueError('Blink affects the mouth')
    patch = tri[dirty[tri].any(1)]
    def face(points):
        a, b, c = points[patch].transpose(1, 0, 2)
        return np.cross(b-a, c-a)
    if np.any(np.sum(face(result.astype(float))*face(raw), axis=1) <= 0.):
        raise ValueError('Reversed lip rim')
    normal = _normals(result.astype(float), q)

    def fitted(shape):
        points = shape['positions'].copy()
        normals = shape['normals'].copy()
        points[touched[ids]] = result[ids[touched[ids]]]
        normals[dirty[ids]] = normal[ids[dirty[ids]]]
        return dict(shape, positions=points, normals=normals)
    return fitted(head), fitted(closed)
