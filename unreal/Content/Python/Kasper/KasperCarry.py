"""Kros. Drape Kasper's right hand over the tuxedo shoulder, without moving his lap."""
import numpy as np

from KasperSeat import _knuckles
from KasperStance import _normals, _smooth


def _turn(points, pivot, degrees, weight):
    # Local P35H axes. The length of the rotation vector is the full bend.
    v = np.deg2rad(degrees)
    angle = np.linalg.norm(v)
    axis = v/angle
    theta = (angle*weight)[:, None]
    cross = np.cross(axis, points-pivot)
    return points+np.sin(theta)*cross+(1.-np.cos(theta))*np.cross(axis, cross)


def fit(standing, seated):
    # The standing arm provides an unambiguous distance along the sleeve.
    # In the bent pose knuckles and forearm can be at the same height.
    x, y, _ = standing['positions'].astype(float).T*100.
    arm = (standing['kind'] == 0) & (x < 0.) & (y < 140.)
    y = y[arm]
    points = seated['positions'].copy()
    local = points[arm].astype(float)*100.
    # Wrist first, then rotate the hand and forearm about the elbow together.
    hand = _turn(local, (-26.293625, 92.689898, 36.925747),
                 (33.981225, -23.850196, -35.887797), _smooth(90., 77., y))
    forearm = _turn(hand, (-35.620071, 106.677715, 22.984499),
                    (-35.595389, -36.290040, -44.547342), _smooth(110., 85., y))
    points[arm] = forearm*.01
    result = dict(seated, positions=points, normals=_normals(seated, points))
    return _knuckles(result, weld=True)
