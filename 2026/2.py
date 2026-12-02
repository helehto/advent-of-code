#!/usr/bin/env python3
from collections import Counter
import sys


def dist(a, b):
    s = "roygbvroygbv"
    i = s.index(a)
    j = s.index(b, i + 1)
    return j - i


def main():
    prog = sys.stdin.read().strip()
    order = "roygbv"

    n = 0
    for c in prog:
        n += dist(order[n % len(order)], c)
    print(n)

    left = Counter(prog)
    n = 0
    while left:
        best = None
        for c, k in left.items():
            d = dist(order[n % len(order)], c) + 6 * (k - 1)
            if not best or d > best[1]:
                best = (c, d)
        n += best[1]
        del left[best[0]]
    print(n)


if __name__ == "__main__":
    main()
