#!/usr/bin/env python3
# pylint: disable=invalid-name
# pylint: disable=line-too-long
# pylint: disable=missing-class-docstring
# pylint: disable=missing-function-docstring
# pylint: disable=missing-module-docstring

from __future__ import annotations

import argparse
import difflib
import json
import os
import shutil
import sqlite3
import subprocess as sp
import sys
import tempfile
import typing as T
from contextlib import ExitStack, contextmanager
from dataclasses import dataclass
from pathlib import Path

import numpy as np
import polars as pl
from tabulate import SEPARATING_LINE, tabulate

T1 = T.TypeVar("T1")
T2 = T.TypeVar("T2")
TMPDIR = Path(os.environ.get("TMPDIR", "/tmp"))


@dataclass
class AocBinary:
    path: Path
    commit: str
    description: str | None


@contextmanager
def jj_workspace(rev: str, path: Path) -> T.Iterator[Path]:
    try:
        sp.check_call(("jj", "--quiet", "workspace", "add", "--revision", rev, path))
        yield Path(path)
    finally:
        sp.check_call(("jj", "workspace", "forget", path.name))
        assert TMPDIR in path.parents  # avoid accidents
        shutil.rmtree(path, ignore_errors=True)


@contextmanager
def binary_for_commit(commit: str) -> T.Iterator[AocBinary]:
    # Note: we deliberately check out the workspace in the same path for all
    # invocations of binary_for_commit() to maximize ccache compilation cache
    # hits.
    workspace = TMPDIR / "tmpdiff-jj-workspace"

    with tempfile.TemporaryDirectory(prefix="aocdiff-") as d:
        exe = Path(d) / f"aoc-{commit}"

        with jj_workspace(commit, workspace):
            env = {**os.environ, "CCACHE_SLOPPINESS": "pch_defines,time_macros"}
            meson_cmd = ["meson", "setup", "--wipe", ".", "build", "-Dunity=on", "-Dunity_size=8"]
            sp.run(meson_cmd, cwd=workspace, stdout=sp.DEVNULL, check=True, env=env)
            sp.run("ninja", cwd=workspace / "build", check=True, env=env)
            exe.write_bytes((workspace / "build" / "aoc").read_bytes())

        exe.chmod(0o755)
        yield AocBinary(exe, commit, None)


def wrap_ansi(s: str, code: str) -> str:
    return f"\x1b[{code}m{s}\x1b[m"


def wrap_color_rgb(s: str, r: int, g: int, b: int) -> str:
    return wrap_ansi(s, f"38;2;{r};{g};{b}")


def colorize(value: T.Any, fmt: str, is_significant: T.Any = True) -> str:
    text = f"{value:{fmt}}"

    if is_significant:
        color = (255, 30, 30) if value >= 0 else (30, 180, 30)
        text = wrap_color_rgb(f"{value:{fmt}}", *color)

    return text


def color_diff(diff: T.Sequence[str]) -> list[str]:
    def color_line(s: str) -> str:
        if s.startswith(("---", "+++")):
            return wrap_ansi(s, "1")
        if s.startswith("@@"):
            return wrap_ansi(s, "36")
        if s.startswith("-"):
            return wrap_ansi(s, "31")
        if s.startswith("+"):
            return wrap_ansi(s, "32")

        return s

    return list(map(color_line, diff))


def diff_solutions(solutions_by_commit: dict[str, dict[tuple[int, int], str]]) -> bool:
    first_commit_hash, first_solutions = next(iter(solutions_by_commit.items()))
    for commit_hash, solutions in solutions_by_commit.items():
        if set(solutions.keys()) != set(first_solutions.keys()):
            print(
                f"Different set of solutions between commits {first_commit_hash} and {commit_hash}!?",
            )
            return False

        for (y, d), sol in first_solutions.items():
            other_sol = solutions[(y, d)]
            if other_sol != sol:
                a = sol.splitlines()
                b = other_sol.splitlines()
                diff = tuple(
                    difflib.unified_diff(
                        a,
                        b,
                        fromfile=f"{y}/{d}: commit {first_commit_hash}",
                        tofile=f"{y}/{d}: commit {commit_hash}",
                        lineterm="",
                    ),
                )
                if diff:
                    print("\n".join(color_diff(diff)))
                    return False

    return True


def run_binaries(
    db: sqlite3.Connection,
    aoc_args: T.Sequence[str],
    binaries: T.Collection[AocBinary],
) -> int:
    json_outputs = {}

    for binary in binaries:
        cmd = (str(binary.path.absolute()), "--json", *aoc_args)
        data = sp.check_output(cmd, encoding="utf-8").strip().splitlines()[-1]
        json_outputs[binary.commit] = json.loads(data)

    # Make sure all solutions are the same.
    if len(json_outputs) > 1:
        solutions_by_commit = {
            commit_hash: {(y, d): sol for y, d, _, sol in d}
            for commit_hash, d in json_outputs.items()
        }
        if not diff_solutions(solutions_by_commit):
            sys.exit(1)

    with db:
        cur = db.execute("INSERT INTO runs DEFAULT VALUES")
        run_id = cur.lastrowid
        assert run_id is not None

        for commit_hash, json_output in json_outputs.items():
            cur = db.execute(
                "INSERT INTO commit_runs (run_id, commit_hash) VALUES (?, ?)",
                (run_id, commit_hash),
            )
            commit_run_id = cur.lastrowid

            for year, day, durations, output in json_output:
                durations = np.array(durations, dtype=np.int64)

                db.execute(
                    """
                INSERT INTO commit_run_stats (
                    commit_run_id,
                    year,
                    day,
                    iterations,
                    min_ns,
                    p10_ns,
                    p25_ns,
                    p50_ns,
                    p75_ns,
                    p90_ns,
                    max_ns,
                    mean_ns
                ) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
                """,
                    (
                        commit_run_id,
                        year,
                        day,
                        len(durations),
                        int(np.min(durations)),
                        int(np.percentile(durations, 10)),
                        int(np.percentile(durations, 25)),
                        int(np.percentile(durations, 50)),
                        int(np.percentile(durations, 75)),
                        int(np.percentile(durations, 90)),
                        int(np.max(durations)),
                        int(np.mean(durations)),
                    ),
                )

    return run_id


def print_timings(db: sqlite3.Connection, run_id: int) -> None:
    commits = db.execute(
        "SELECT commit_hash FROM commit_runs WHERE run_id = ?", (run_id,),
    ).fetchall()
    commits = [c for (c,) in commits]
    assert len(commits) in (1, 2)

    df = pl.read_database(
        """
    SELECT
        year,
        day,
        min_ns,
        p50_ns,
        mean_ns,
        commit_hash
    FROM commit_run_stats
    JOIN commit_runs ON id = commit_run_id
    WHERE run_id = :run_id
    """,
        db,
        execute_options={"parameters": {"run_id": run_id}},
    ).with_columns(
        (pl.col("min_ns") / 1e3).alias("min_us"),
        (pl.col("p50_ns") / 1e3).alias("p50_us"),
        (pl.col("mean_ns") / 1e3).alias("mean_us"),
    )

    dfs = df.partition_by("commit_hash", include_key=False, as_dict=True)
    df0 = dfs[(commits[0],)].sort(["year", "day"])

    if len(commits) == 1:
        headers = ("Year", "Day", "min t (μs)", "avg t (μs)")
        rows = [
            (year, day, min_us, mean_us)
            for year, day, min_us, mean_us in df0.select(
                ("year", "day", "min_us", "mean_us"),
            ).iter_rows()
        ]
        if len(rows) > 1:
            r = ("", "", df0["min_us"].sum(), df0["mean_us"].sum())
            rows.append(SEPARATING_LINE)
            rows.append(r)
        print(tabulate(rows, headers=headers))
        return

    df1 = dfs[(commits[1],)].sort(["year", "day"])

    cols = [
        df0["min_us"].alias("min0_us"),
        df1["min_us"].alias("min1_us"),
        (df1["min_us"] - df0["min_us"]).alias("delta_min_us"),
        ((df1["min_us"] - df0["min_us"]) / df0["min_us"]).alias("delta_min_rel"),
        df0["mean_us"].alias("mean0_us"),
        df1["mean_us"].alias("mean1_us"),
        (df1["mean_us"] - df0["mean_us"]).alias("delta_mean_us"),
        ((df1["mean_us"] - df0["mean_us"]) / df0["mean_us"]).alias("delta_mean_rel"),
    ]
    delta = df0.select(pl.col(["year", "day"])).with_columns(cols)

    headers = (
        "Year",
        "Day",
        "min t₀",
        "min t₁",
        "Δmin",
        "Δmin%",
        "avg t₀",
        "avg t₁",
        "Δavg",
        "Δavg%",
    )

    rows = []
    for (
        year,
        day,
        min0_us,
        min1_us,
        delta_min_us,
        delta_min_rel,
        mean0_us,
        mean1_us,
        delta_mean_us,
        delta_mean_rel,
    ) in delta.iter_rows():
        min_significant = abs(delta_min_rel) >= 0.1
        mean_significant = abs(delta_mean_rel) >= 0.1

        r = (
            year,
            day,
            min0_us,
            min1_us,
            colorize(delta_min_us, ".2f", min_significant),
            colorize(delta_min_rel, "+.1%", min_significant),
            mean0_us,
            mean1_us,
            colorize(delta_mean_us, ".2f", mean_significant),
            colorize(delta_mean_rel, "+.1%", mean_significant),
        )
        rows.append(r)

    if len(rows) > 1:
        rows.append(SEPARATING_LINE)
        delta_sum = delta["min1_us"].sum() - delta["min0_us"].sum()
        delta_sum_significant = abs(delta_sum / delta["min0_us"].sum()) >= 0.1
        mean_sum = delta["mean1_us"].sum() - delta["mean0_us"].sum()
        mean_sum_significant = abs(mean_sum / delta["mean0_us"].sum()) >= 0.1
        r = (
            "",
            "",
            delta["min0_us"].sum(),
            delta["min1_us"].sum(),
            colorize(delta_sum, ".2f", delta_sum_significant),
            colorize(delta_sum / delta["min0_us"].sum(), "+.1%", delta_sum_significant),
            delta["mean0_us"].sum(),
            delta["mean1_us"].sum(),
            colorize(mean_sum, ".2f", mean_sum_significant),
            colorize(mean_sum / delta["mean0_us"].sum(), "+.1%", mean_sum_significant),
        )
        rows.append(r)

    print(tabulate(rows, headers=headers))


def jj_resolve_revs(revset: str) -> list[str]:
    cmd = (
        "jj", "log",
        "--no-graph",
        "--revision", revset,
        "--limit", "3",
        "--template", "self.commit_id() ++ '\n'",
    )
    output = sp.check_output(cmd, encoding="utf-8")
    commits = output.strip().splitlines()
    if len(commits) == 3:
        sys.exit(f"error: Revset {revset!r} contains more than two commits")
    if len(commits) == 0:
        sys.exit(f"error: Revset {revset!r} contains no commits")
    return list(reversed(commits))


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("-r", "--revset", metavar="REVSET")
    parser.add_argument("--diff", action="store_true")
    parser.add_argument("aoc_args", nargs="*")
    args = parser.parse_args()

    revset = args.revset
    if revset is None:
        revset = "heads(::@ ~ empty()) | heads(::@ ~ empty())-" if args.diff else "@"
    commit_hashes = jj_resolve_revs(revset)

    conn = sqlite3.connect("../scratch/aoc.db", autocommit=False)

    with conn:
        conn.executescript(
            """
        CREATE TABLE IF NOT EXISTS runs (
            id INTEGER PRIMARY KEY,
            timestamp DATETIME DEFAULT CURRENT_TIMESTAMP
        );
        CREATE TABLE IF NOT EXISTS commit_runs (
            id INTEGER PRIMARY KEY,
            run_id INTEGER NOT NULL,
            commit_hash TEXT NOT NULL,
            FOREIGN KEY(run_id) REFERENCES runs(id)
        );
        CREATE TABLE IF NOT EXISTS commit_run_stats (
            commit_run_id INTEGER NOT NULL,
            year INTEGER NOT NULL,
            day INTEGER NOT NULL,
            iterations INTEGER NOT NULL,
            min_ns INTEGER NOT NULL,
            p10_ns INTEGER NOT NULL,
            p25_ns INTEGER NOT NULL,
            p50_ns INTEGER NOT NULL,
            p75_ns INTEGER NOT NULL,
            p90_ns INTEGER NOT NULL,
            max_ns INTEGER NOT NULL,
            mean_ns INTEGER NOT NULL,
            FOREIGN KEY(commit_run_id) REFERENCES commit_runs(id)
        );
        """,
        )

    with ExitStack() as stack:
        binaries = [
            stack.enter_context(binary_for_commit(commit_hash))
            for commit_hash in commit_hashes
        ]
        run_id = run_binaries(conn, tuple(args.aoc_args), binaries)
        print_timings(conn, run_id)


if __name__ == "__main__":
    main()
