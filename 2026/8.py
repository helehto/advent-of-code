#!/usr/bin/env python3
import re
import sys


def seed_char(seed, i):
    while i >= len(seed):
        j = i - len(seed)
        # Which step was this character generated in? (inverse triangular number)
        s = int(((8 * j + 1) ** 0.5 - 1) / 2)
        # The offset within the input chunk of that step:
        off = s - j + (s * (s + 1)) // 2
        i = s + off
    return seed[i]


def main():
    seed, start, n = re.findall(r":\s*(.+)$", sys.stdin.read(), re.M)
    start = int(start) - 1
    n = int(n)
    print("".join(seed_char(seed, start + i) for i in range(n)))
    print("".join(seed_char(seed, start + i + 100000000000000) for i in range(n)))


if __name__ == "__main__":
    main()
