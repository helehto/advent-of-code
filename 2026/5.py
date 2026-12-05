#!/usr/bin/env python3
import re
import sys
from collections import deque


def f(op, n):
    if op[0] == "*":
        return n * int(op[1:])
    elif op[0] == "/":
        return n // int(op[1:])
    elif len(t := op.split("->")) == 2:
        return int(str(n).replace(*t))
    elif op == "oct":
        return int(f"{n:o}")  # oh n:o
    elif op == "bksp":
        return n // 10
    else:
        return 10 * n + int(op)


def search(ops, max_depth):
    seen = set()
    q = deque([(0, 0)])

    while q:
        n, depth = q.popleft()
        if n not in seen:
            seen.add(n)
            if depth < max_depth:
                for op in ops:
                    k = f(op, n)
                    k = k if k < 10000 else n
                    q.append((k, depth + 1))

    return seen


def main():
    ops = [x[1:-1] for x in sys.stdin.read().split()]
    print(sum(search(ops, 3)))
    print(sum(search(ops, 10000)))


if __name__ == "__main__":
    main()
