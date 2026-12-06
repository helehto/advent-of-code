#!/usr/bin/env python3
import itertools
import re
import sys
import networkx as nx
import z3


def main():
    G = nx.Graph()
    for line in sys.stdin.read().strip().splitlines():
        u, *vs = map(int, re.findall(r"\d+", line))
        G.add_edges_from((u, v) for v in vs)

    # Part 1: the center minimizes the maximum distance to any other node.
    paths = dict(nx.all_pairs_shortest_path_length(G))
    longest = {k: max(v.values()) for k, v in paths.items()}
    print(min(longest, key=longest.get))

    # The corners maximize the maximum distance to any other node. We only care
    # about three of them, since the fourth is fixed by the other three.
    corners = sorted(longest, key=longest.get)[-3:]

    solver = z3.Solver()

    pos = {
        1: z3.Ints("x1 y1"),
        2: z3.Ints("x2 y2"),
        3: z3.Ints("x3 y3"),
        2026: z3.Ints("x y"),
        corners[0]: z3.Ints("cx0 cy0"),
        corners[1]: z3.Ints("cx1 cy1"),
        corners[2]: z3.Ints("cx2 cy2"),
    }

    # (non-singular) affine transformation
    xx, xy, yx, yy, tx, ty = z3.Ints("xx xy yx yy tx ty")
    solver.add(xx * yy - xy * yx != 0)

    # Fix positions of lights 1, 2, 3 under the affine transform.
    for i,ref_x,ref_y in (1, 47, 30), (2, 29, 59), (3, 56, 35):
        x, y = pos[i]
        solver.add(xx * x + xy * y + tx == ref_x)
        solver.add(yx * x + yy * y + ty == ref_y)

    # Fix known shortest path lengths between all involved nodes.
    for (u, (x0, y0)), (v, (x1, y1)) in itertools.combinations(pos.items(), 2):
        solver.add(z3.Abs(x1 - x0) + z3.Abs(y0 - y1) == paths[u][v])

    solver.check()
    m = solver.model()
    xx = m[xx].as_long()
    xy = m[xy].as_long()
    yx = m[yx].as_long()
    yy = m[yy].as_long()
    tx = m[tx].as_long()
    ty = m[ty].as_long()
    x, y = m[pos[2026][0]].as_long(), m[pos[2026][1]].as_long()
    print(xx * x + xy * y + tx, yx * x + yy * y + ty, sep=",")


if __name__ == "__main__":
    main()
