#!/usr/bin/env python3
import sys

from scipy.cluster.hierarchy import DisjointSet


JOINS = {
    "U": {"F", "7", "|"},
    "D": {"L", "J", "|"},
    "L": {"L", "F", "-"},
    "R": {"7", "J", "-"},
}

PIECE_DIRS = {
    "F": ((1, 0), (0, 1)),
    "7": ((1, 0), (0, -1)),
    "L": ((-1, 0), (0, 1)),
    "J": ((-1, 0), (0, -1)),
    "-": ((0, -1), (0, 1)),
    "|": ((-1, 0), (1, 0)),
}


def iter2d(grid):
    for i, row in enumerate(grid):
        for j, c in enumerate(row):
            yield i, j, c


def cost(grid):
    us = {"|": 2, "-": 3, "F": 5, "7": 7, "L": 11, "J": 13}
    return sum((i + (j - 1) * 1000) * k for i, j, c in iter2d(grid) if (k := us.get(c)))


def unresolved_neighbors(grid, i, j):
    for di, dj in ((-1, 0), (1, 0), (0, -1), (0, 1)):
        ii, jj = i + di, j + dj
        if grid[ii][jj] == ".":
            yield (ii, jj)


def admissible(grid, i, j):
    result = set()

    u = grid[i - 1][j]
    d = grid[i + 1][j]
    l = grid[i][j - 1]
    r = grid[i][j + 1]

    u_no = u not in JOINS["U"]
    d_no = d not in JOINS["D"]
    l_no = l not in JOINS["L"]
    r_no = r not in JOINS["R"]
    u_ok = not u_no or u == "."
    d_ok = not d_no or d == "."
    l_ok = not l_no or l == "."
    r_ok = not r_no or r == "."

    if u_ok and d_ok and l_no and r_no:
        result.add("|")
    if l_ok and r_ok and u_no and d_no:
        result.add("-")
    if r_ok and d_ok and l_no and u_no:
        result.add("F")
    if l_ok and d_ok and u_no and r_no:
        result.add("7")
    if u_ok and l_ok and d_no and r_no:
        result.add("J")
    if u_ok and r_ok and l_no and d_no:
        result.add("L")

    return result


def force(grid):
    while True:
        changed = False
        for i, j, c in iter2d(grid):
            if c == "." and len(cc := admissible(grid, i, j)) == 1:
                changed = True
                grid[i][j] = cc.pop()
        if not changed:
            break


def force_from(grid, start_i, start_j, c):
    grid[start_i][start_j] = c
    resolved = {(start_i, start_j): c}
    pending = set(unresolved_neighbors(grid, start_i, start_j))

    while pending:
        ci, cj = pending.pop()
        if not (cc := admissible(grid, ci, cj)):
            return resolved, False
        if len(cc) == 1:
            grid[ci][cj] = resolved[ci, cj] = cc.pop()
            pending.update(unresolved_neighbors(grid, ci, cj))

    return resolved, True


def placed_edges(grid, placed):
    for u, c in placed.items():
        ui, uj = u
        for di, dj in PIECE_DIRS[c]:
            vi, vj = v = (ui + di, uj + dj)
            if grid[vi][vj] != "." and (u < v or v not in placed):
                yield u, v


def cycle(grid, ds, placed):
    temp = DisjointSet(placed)
    for u, v in placed_edges(grid, placed):
        v = ds[v]
        temp.add(v)
        if not temp.merge(u, v):
            return temp.subset_size(u) == ds.n_subsets and "win"
    return "ok"


def search(grid, blank):
    ds = DisjointSet((i, j) for i, j, c in iter2d(grid) if c != "#")
    for i, j, c in iter2d(grid):
        if c in ("F", "7", "|") and grid[i + 1][j] != ".":
            ds.merge((i, j), (i + 1, j))
        if c in ("F", "L", "-") and grid[i][j + 1] != ".":
            ds.merge((i, j), (i, j + 1))

    while blank:
        for i, j in blank:
            candidates = []
            for c in admissible(grid, i, j):
                placed, ok = force_from(grid, i, j, c)
                if ok:
                    status = cycle(grid, ds, placed)
                    if status == "win":
                        return
                    if status == "ok":
                        candidates.append(placed)
                for ii, jj in placed:
                    grid[ii][jj] = "."

            if len(candidates) == 1:
                placed = candidates[0]
                for (ii, jj), c in placed.items():
                    grid[ii][jj] = c
                for u, v in placed_edges(grid, placed):
                    ds.merge(u, v)
                blank -= placed.keys()
                break


def main():
    rows = sys.stdin.read().strip().splitlines()
    w = len(rows[0]) + 2
    grid = [["#"] * w, *(["#", *row, "#"] for row in rows), ["#"] * w]

    force(grid)
    print(cost(grid))

    search(grid, {(i, j) for i, j, c in iter2d(grid) if c == "."})
    print(cost(grid))


if __name__ == "__main__":
    main()
