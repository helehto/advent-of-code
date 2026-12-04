#!/usr/bin/env python3
import sys


def search(s):
    for n in range(1,len(s)):
        pat = [{'r', 'o', 'y', 'g', 'b', 'v'} for _ in range(n)]

        for i, c in enumerate(s):
            if c != '?':
                pat[i % n] &= {c}
                if not pat[i % n]:
                    break
        else:
            return n

    return len(s)

def main():
    lines = sys.stdin.read().strip().splitlines()
    print(sum(map(search, lines)))
    print(search("".join(lines)))


if __name__ == "__main__":
    main()
