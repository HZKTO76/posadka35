"""Set the cheek and jaw contours on Kasper's subdivided cage, in millimetres."""
import numpy as np

from KasperCloth import _smooth as ease
from KasperHead import _normals


def fit(head):
    ids = head['source_vertex']
    first = np.unique(ids, return_index=True)[1]
    original = head['positions'][first].astype('f8')*1000.
    xyz = original.copy()
    x, y, z = original.T
    side, width = np.sign(x), abs(x)
    # Hold the collar, the ears, the eyelid margins and the saddle of the
    # sunglasses. Broaden the high cheek and soften the ledge under the ear.
    front = ease(66., 114., z)
    cheek = (ease(28., 68., width)*ease(71., 108., z)
             *ease(1552., 1596., y)*ease(1646., 1611., y))
    xyz[:, 0] += side*cheek*(2.6+side*.41)
    # Carry the cheek volume out to the silhouette above the jowl, clear
    # of the spectacle arms and the back of the ear.
    malar = (ease(56., 93., width)*ease(1544., 1584., y)*ease(1631., 1584., y)
             *ease(36., 73., z))
    xyz[:, 0] += side*malar*(4.2-.15*side)
    xyz[:, 2] += (7.8-.51*side)*cheek
    xyz[:, 1] += cheek*(1.5-.52*side)
    # The fold under the chin is shallow in the front view. Distribute
    # the soft tissue across the UV cut, retaining the tip of the chin.
    throat = front*ease(1510., 1540., y)*ease(1576., 1545., y)*ease(93., 43., width)
    pocket = ease(162., 124., z)
    xyz[:, 2] += throat*(3.+16.*pocket)
    jaw = front*ease(1518., 1552., y)*ease(1615., 1578., y)*ease(30., 50., width)*ease(88., 51., width)
    xyz[:, 2] += jaw*(6.2+1.2*side)
    # Slight asymmetric smile. Keep the midline, teeth and lip seal.
    lip = ease(105., 133., z)*ease(1566., 1584., y)*ease(1622., 1607., y)
    corner = lip*ease(19., 34., width)*ease(54., 32., width)
    xyz[:, 0] += .08*x*lip*ease(66., 32., width)
    xyz[:, 1] += corner*(.40-.10*side)
    # Ease the transition from the submental recess to the side of the neck.
    # Work across the original quad rings, never across unrelated nearby skin.
    q = ids[head['triangles'].reshape(-1, 6)[:, [0, 1, 2, 5]]]
    i, j = q.ravel(), np.roll(q, 1, axis=1).ravel()
    weights = 1./np.linalg.norm(original[i]-original[j], axis=1)
    gain = (.36*throat+.23*cheek)/np.bincount(i, weights=weights)
    for _ in range(4):
        delta = np.zeros_like(xyz)
        np.add.at(delta, i, (xyz[j]-xyz[i])*weights[:, None])
        xyz += delta*gain[:, None]
    dirty = np.zeros(len(first), bool)
    dirty[q[(xyz != original).any(1)[q].any(1)]] = True
    normals = head['normals'].copy()
    normals[dirty[ids]] = _normals(xyz, q)[ids[dirty[ids]]]
    ao = head['ao'].astype(float)
    ao += .42*throat[ids]*(255.-ao)
    return dict(head, positions=(xyz[ids]*.001).astype('f4'), normals=normals, ao=np.rint(ao).astype('u1'))
