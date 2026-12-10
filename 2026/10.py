#!/usr/bin/env python3
import heapq
import itertools as it
import math
import sys


def iter2d(grid, needle=None):
    for i, row in enumerate(grid):
        for j, c in enumerate(row):
            if c == (needle or c):
                yield i, j, c


def neighbors(grid, i, j):
    yield (i - 1, j)
    yield (i, j - 1)
    yield (i + 1, j)
    yield (i, j + 1)


def bfs(grid, init):
    dist = {init: 0}
    visited = set()
    q = [(0, init)]
    queued = set(init)

    while q:
        cost, u = heapq.heappop(q)
        visited.add(u)
        queued.discard(u)

        for v in neighbors(grid, *u):
            if v not in visited and grid[v[0]][v[1]] != "#":
                alt = cost + 1
                d = dist.get(v, math.inf)
                if alt < d:
                    dist[v] = alt
                    d = alt
                if v not in queued:
                    heapq.heappush(q, (d, v))
                    queued.add(v)

    return dist


def joint_neighbors(grid, state):
    for di, dj in ((-1, 0), (1, 0), (0, -1), (0, 1)):
        new_state = []
        for i, j in state:
            ii, jj = i + di, j + dj
            if grid[ii][jj] == "#":
                new_state.append((i, j))
            else:
                new_state.append((ii, jj))
        yield tuple(new_state)


# A*, because the state explodes and becomes too big for naive BFS/Dijkstra
def joint_search(grid, init, goal):
    dist_from_goal = [bfs(grid, g) for g in goal]

    def h(state):
        return max((d.get(pos, math.inf) for d, pos in zip(dist_from_goal, state)))

    dist = {init: 0}
    q = [(h(init), 0, init)]

    while q:
        _, cost, u = heapq.heappop(q)
        cost = -cost
        if cost != dist[u]:
            continue
        if u == goal:
            return dist

        for v in joint_neighbors(grid, u):
            alt = cost + 1
            if alt < dist.get(v, math.inf):
                dist[v] = alt
                heapq.heappush(q, (alt + h(v), -alt, v))


def part1(grids):
    prod = 1
    for grid in grids:
        robots = [j for _, j, _ in iter2d(grid, "@")]
        subgrid_sum = 0
        for j, k in it.pairwise(robots + [len(grid[0])]):
            subgrid = [row[j - 1 : k] for row in grid]
            dist = bfs(subgrid, (1, 1))
            subgrid_sum += dist[(len(subgrid) - 2, len(subgrid[0]) - 2)]
        prod *= subgrid_sum
    return prod


def part2(grids):
    prod = 1
    for grid in grids:
        state = tuple((i, j) for i, j, _ in iter2d(grid, "@"))
        goal = tuple((i, j) for i, j, _ in iter2d(grid, "S"))
        prod *= joint_search(grid, state, goal)[goal]
    return prod


def main():
    sections = sys.stdin.read().strip().split("\n\n")
    grids = [[list(row) for row in section.splitlines()] for section in sections]
    print(part1(grids))
    print(part2(grids))


if __name__ == "__main__":
    main()
