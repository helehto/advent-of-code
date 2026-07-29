This repository contains my solutions for [Advent of Code](https://adventofcode.com/)
problems, starting from 2015.

Most code here is C++ and focuses exclusively on solving the problems as fast
as possible on a CPU, using multithreading and SIMD where possible. Certain
problems also have standalone solutions in various languages; these are not
written with performance in mind, but for speedrunning (Python) or getting a
feel for other languages.

This is mostly an excuse for me to learn and experiment with newer C++ features
and performance optimization using bite-sized problems. I try not to have the
code be eye-bleedingly bad, but it may or may not be readable for anyone else
and is emphatically _not_ to be taken as an example of good solutions, good
style, good practices, or good anything else really. (Some solutions are fairly
well documented though, e.g. [2017/17](2017/17.cc), [2019/22](2019/22.cc) and
[2024/25](2024/25.cc).)

Input is assumed to be an Advent of Code example taken from the problem
description or a personal input file, i.e. valid and well-formed. Error
handling is minimal, and erroneous input will likely yield a garbage answer or
crash. Do **not** run this on untrusted data.

I have only run this on my single set of input files. A few solutions are more
or less hard-coded for my input, and I haven't bothered making them more
general, but most solvers should give the correct answer for any valid input.

Benchmarks
----------

None yet. :(

I'll get around to writing a script to generate a table and/or fancy diagrams
here some day.

Building and running
--------------------
A fairly recent version of GCC or Clang with support for C++23 is required (I
have tested with GCC 16.1.1). There are two third-party dependencies:
[fmt](https://fmt.dev) and [Highway](https://github.com/google/highway). The
repository contains a Meson wrap for the latter, which will download and build
it if not present on the system.

This currently only compiles and runs on x86-64 Linux with AVX2 (with AVX-512
used if available) and AArch64 with NEON (tried on Raspberry Pi 5).

## Build
    git clone https://github.com/helehto/advent-of-code
    cd advent-of-code
    mkdir build
    meson setup . build
    cd build
    meson compile

## Run

Place your input(s) in the `inputs` directory, named `input-YEAR-DAY.txt` with
no leading zeroes, e.g. `input-2015-4.txt`. Then run `./aoc 2015/4` from the
build directory to run the solver.

Licenses
--------
The source code in this repository is licensed under the GNU Affero General
Public License, version 3 or later. See the LICENSE file for details.

Third-party dependencies are copyrighted by their respective authors and
licensed under their respective licenses. They are not bundled here; refer to
their source and license files for details.

| Name    | Homepage                         | License                                                                        |
|---------|----------------------------------|--------------------------------------------------------------------------------|
| fmt     | https://fmt.dev                  | MIT ([link](https://github.com/fmtlib/fmt/blob/main/LICENSE))                  |
| Highway | https://google.github.io/highway | Apache-2.0 ([link](https://github.com/google/highway/blob/master/LICENSE))     |
