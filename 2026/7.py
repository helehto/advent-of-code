#!/usr/bin/env python3
import re
import sys
import z3


def main():
    solver = z3.Solver()
    v = {}

    def var(name):
        if name not in v:
            v[name] = z3.Reals(f"x{name} y{name}")
        return v[name]

    for line in sys.stdin.read().splitlines():
        if m := re.fullmatch(r"(.*) is at (\d+),(\d+)", line):
            x, y = var(m[1])
            solver.add(x == int(m[2]), y == int(m[3]))
        elif m := re.fullmatch(r"(.*) is ([+-]?\d+),([+-]?\d+) from (.*)", line):
            x1, y1 = var(m[1])
            x2, y2 = var(m[4])
            solver.add(x1 - x2 == int(m[2]), y1 - y2 == int(m[3]))
        elif m := re.fullmatch(r"(.*) is between (.*) and (.*)", line):
            x1, y1 = var(m[1])
            x2, y2 = var(m[2])
            x3, y3 = var(m[3])
            solver.add(x1 == (x2 + x3) / 2, y1 == (y2 + y3) / 2)

    solver.check()
    m = solver.model()
    for u in ("SHOVEL", "X"):
        x, y = v[u]
        print(m[x], m[y], sep=",")


if __name__ == "__main__":
    main()
