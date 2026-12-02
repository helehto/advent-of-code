#!/usr/bin/env python3
from collections import Counter
import sys


def cost(pos, dest):
    order = "roygbvroygbv"
    return order[(pos + 1) % 6 :].index(dest) + 1


def main():
    prog = sys.stdin.read().strip()

    pos = 0
    for c in prog:
        pos += cost(pos, c)
    print(pos)

    pos = 0
    left = set(prog)
    while left:
        n, c = max((cost(pos, k), k) for k in left)
        pos += n + 6 * (prog.count(c) - 1)
        left.remove(c)
    print(pos)


if __name__ == "__main__":
    main()
