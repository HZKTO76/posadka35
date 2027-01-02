"""Rigid P35M-to-2114 transform corresponding to APosadkaCar::TurnWheel."""
import math
import subprocess

import numpy as np


def wheel_transform(exe, steer):
    if not math.isfinite(steer) or abs(steer) > .74:
        raise ValueError('front wheel angle outside physical range')
    values = np.fromstring(subprocess.check_output([exe.resolve(), '--wheel']), sep=' ')
    if values.shape != (6,) or not np.isfinite(values).all():
        raise ValueError('missing column pivot')
    stock, pivot = values.reshape(2, 3)
    x, z = -math.cos(.42), -math.sin(.42)
    cross = np.array([[0., -z, 0.], [z, 0., -x], [0., x, 0.]])
    angle = 3.2*steer
    turn = np.eye(3) + math.sin(angle)*cross + (1. - math.cos(angle))*(cross @ cross)
    return turn, pivot - turn @ stock
