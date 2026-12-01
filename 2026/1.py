#!/usr/bin/env python3
from collections import Counter
import sys


def main():
    c = Counter(map(int, sys.stdin.read().split()))
    m = sorted(c.items(), key=lambda x: -x[1])
    t = [k for k, _ in m]
    print(t[0] * t[1] * t[2])
    print(t[-1] * t[-2] * t[-3])


if __name__ == "__main__":
    main()
