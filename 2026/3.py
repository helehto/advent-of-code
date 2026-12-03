#!/usr/bin/env python3
import sys


def main():
    lines = sys.stdin.read().strip().splitlines()
    n, m = len(lines), len(lines[0])
    trees = {(i, j) for i in range(n) for j in range(m) if lines[i][j] == "#"}

    def count(max_skew):
        squares = set()

        for i in range(n):
            for j in range(m):
                for size in range(1, min(n - i, m - j)):
                    for skew in range(max_skew):
                        if (a := (i, j + skew)) not in trees: continue
                        if (b := (i + skew, j + size)) not in trees: continue
                        if (c := (i + size, j + size - skew)) not in trees: continue
                        if (d := (i + size - skew, j)) not in trees: continue
                        squares.add(tuple(sorted((a, b, c, d))))

        return len(squares)

    print(count(1))
    print(count(min(n, m)))


if __name__ == "__main__":
    main()
