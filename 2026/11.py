#!/usr/bin/env python3
import math
import re
import sys


def run(ops, acc=2026):
    for l, op, r, cmp, k in ops:
        if cmp == "<" and not (acc < k):
            continue
        if cmp == ">" and not (acc > k):
            continue

        acc = acc + int(r) if op == "+" else int(l) - acc

    return acc


def merge(intervals):
    result = []
    for lo, hi in sorted(intervals):
        if lo <= hi:
            if result and lo <= result[-1][1] + 1:
                a, b = result[-1]
                result[-1] = (a, max(b, hi))
            else:
                result.append((lo, hi))
    return result


def invert(ops, target=2026):
    intervals = [(target, target)]
    for l, op, r, cmp, k in reversed(ops):
        offset = int(r) if op == "+" else int(l)
        above = k + 1 if cmp == ">" else -math.inf
        below = k - 1 if cmp == "<" else math.inf

        prev = []
        for lo, hi in intervals:
            if cmp == "<":
                prev.append((max(lo, k), hi))
            if cmp == ">":
                prev.append((lo, min(hi, k)))

            lo -= offset
            hi -= offset
            if op == "-":
                lo, hi = -hi, -lo
            prev.append((max(lo, above), min(hi, below)))

        if not (intervals := merge(prev)):
            break

    return sum(hi - lo + 1 for lo, hi in intervals)


def main():
    ops = []
    for line in sys.stdin.read().splitlines():
        l, op, r, cmp, k = re.fullmatch(r"acc = (.+?) (.) (.+?)(?: if acc (.) (.*))?", line).groups()
        ops.append((l, op, r, cmp, int(k) if k else None))

    print(run(ops))
    print(invert(ops))


if __name__ == "__main__":
    main()
