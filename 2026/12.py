#!/usr/bin/env python3
import heapq
import itertools as it
import math
import re
import sys
from collections import deque

REVERSE = {"N": "S", "S": "N", "E": "W", "W": "E"}
DY = {"N": -1, "S": 1, "E": 0, "W": 0}
DX = {"N": 0, "S": 0, "E": 1, "W": -1}


def neighbors(grid, i, j):
    if i - 1 >= 0:
        yield (i - 1, j), "N"
    if j - 1 >= 0:
        yield (i, j - 1), "W"
    if i + 1 < len(grid):
        yield (i + 1, j), "S"
    if j + 1 < len(grid[0]):
        yield (i, j + 1), "E"


def bfs(grid, init):
    dist = {v: 0 for v in init}
    q = deque([(0, v) for v in init])

    while q:
        d, u = q.popleft()
        for v, _ in neighbors(grid, *u):
            if v not in dist and grid[v[0]][v[1]] != "#":
                dist[v] = d + 1
                q.append((d + 1, v))

    return dist


def dijkstra(grid, base, init):
    dist = {init: 0}
    result = {}
    q = [(0, init)]

    while q:
        d, (u, enter_dir) = heapq.heappop(q)
        if not (0 <= u[0] < len(grid) and 0 <= u[1] < len(grid[0])):
            result[REVERSE[enter_dir]] = d - 1
            continue

        this_room = grid[u[0]][u[1]]
        for exit_dir, cost in base[this_room][enter_dir].items():
            v = (u[0] + DY[exit_dir], u[1] + DX[exit_dir])
            alt = d + cost + 1
            if alt < dist.get(v, math.inf):
                e = (v, REVERSE[exit_dir])
                dist[e] = alt
                heapq.heappush(q, (alt, e))

    return result


def main():
    sections = sys.stdin.read().strip().split("\n\n")
    n = len(sections[1].splitlines())
    rooms = {}

    entrances = {
        (0, n // 2): "N",
        (n // 2, 0): "W",
        (n // 2, n - 1): "E",
        (n - 1, n // 2): "S",
    }

    base = {}
    for room, rec, mundane in it.batched(sections, 3):
        (name,) = re.findall(r'Room "(.)":', room.strip())
        rooms[name] = rec.splitlines()

        d = {"N": {}, "S": {}, "E": {}, "W": {}}
        for u, entrance_c in entrances.items():
            dist = bfs(mundane.splitlines(), [u])
            for v, exit_c in entrances.items():
                if u != v and (dd := dist.get(v)):
                    d[entrance_c][exit_c] = dd

        base[name] = d

    for _ in range(9):
        next_layer = {}
        for name, room in rooms.items():
            d = {c: dijkstra(room, base, (u, c)) for u, c in entrances.items()}
            next_layer[name] = d
        base = next_layer

    print(base["T"]["W"]["E"])


if __name__ == "__main__":
    main()
