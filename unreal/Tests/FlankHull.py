"""Generate PosadkaMirror::Mount::Shape from both P35M mirrors.

Regeneration only (NumPy and SciPy). The table itself needs neither dependency.
Both meshes contribute in the same local frame. Add an extreme point along the
most violated outer face normal until every original vertex lies inside. The
distance from each new point to some original vertex bounds the overestimate
of the support function for all unit normals, not just the sampled directions.
"""
import argparse
from pathlib import Path
import sys

import numpy as np
from scipy.spatial import ConvexHull

from FlankView import sections


def generate(directory, padding_mm):
    sides = []
    for side, suffix in ((-1, "l"), (1, "r")):
        path = directory/f"niva_mirror_{suffix}.p35"
        xyz = np.concatenate([v[np.unique(f)] for _, v, _, f in sections(path)])
        sides.append(np.unique(xyz*[1, side, 1], axis=0))
    mesh = np.unique(np.concatenate(sides), axis=0)
    extreme = mesh[ConvexHull(mesh).vertices]

    def support(normal):
        vertex = extreme[(extreme @ normal).argmax()]
        return np.round(vertex + normal*(padding_mm*.1), 2)

    points = np.array([support(n) for n in np.vstack([np.eye(3), -np.eye(3)])])
    while True:
        facets = ConvexHull(points).equations
        normals = facets[:, :3]
        violation = np.max(normals @ extreme.T, axis=1) + facets[:, 3]
        if violation.max() < -.001:
            break
        if len(points) >= 120:
            raise ValueError("Panel.Support capacity exceeded, increase padding")
        points = np.vstack([points, support(normals[violation.argmax()])])

    # The leading lip is recessed between the cup rim and its stem.
    # Sample this contour explicitly for contacts with a finite wall edge.
    for across in (85.6, 86., 86.5, 87., 89., 90., 92., 95.):
        candidates = mesh[mesh[:, 1] > across]
        points = np.vstack([points, np.round(candidates[candidates[:, 0].argmax()], 2)])
    if len(points) > 120:
        raise ValueError("Panel.Support capacity exceeded, increase padding")
    for suffix, verts in zip("lr", sides):
        margin = -np.max(normals @ verts.T + facets[:, 3, None])
        excess = np.max(np.min(np.linalg.norm(points[:, None, :]-verts, axis=2), axis=1))
        if margin < .001 or excess > padding_mm*.1 + .009:
            raise ValueError(("bounds", suffix, margin, excess))
        print(f"{suffix}: {len(points)} contacts, clearance {margin*10:.5f}..{excess*10:.5f} mm",
              file=sys.stderr)
    return points


def write(points):
    print("    static const auto& Shape(int S)")
    print("    {")
    print("        static constexpr std::array<Vec,%d> Right{{" % len(points))
    for offset in range(0, len(points), 4):
        row = points[offset:offset+4] * .01
        print("            " + "".join(f"{{-{y:.4f},{z:.4f},{x:.4f}}}," for x, y, z in row))
    print("        }};")
    print("        static constexpr auto Left=[]")
    print("        {")
    print("            auto Points=Right;")
    print("            for (auto& P:Points) P.X=-P.X;")
    print("            return Points;")
    print("        }();")
    print("        return S<0 ? Left : Right;")
    print("    }")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mirrors", type=Path)
    parser.add_argument("--padding-mm", type=float, default=1.3)
    args = parser.parse_args()
    write(generate(args.mirrors, args.padding_mm))
