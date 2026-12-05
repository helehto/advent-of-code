#include <algorithm>
#include <aoc/base.h>
#include <aoc/macros.h>
#include <aoc/string.h>
#include <array>
#include <cstddef>
#include <cstdint>
#include <hwy/highway.h>
#include <string_view>
#include <utility>
#include <vector>

namespace aoc_2026_3 {

namespace hn = hwy::HWY_NAMESPACE;
using D = hn::CappedTag<uint64_t, 4>;

struct PaddedU256 {
    // Only the first 256 bits (4xu64) are used. The last 256 bits are zeroed
    // to be able to implement variable shifts branchlessly, by enabling
    // unaligned loads that overlap the zero padding without going out of
    // bounds.
    alignas(64) std::array<uint64_t, 8> limbs;
};

// 256-bit variable right shift.
static PaddedU256 shr(const PaddedU256 &u, size_t k)
{
    const size_t o = k / 64;
    const size_t s = k % 64;
    const hn::Vec<D> carry_mask = hn::Set(D(), s ? UINT64_MAX : 0);
    const size_t sinv = s ? 64 - s : 0;

    PaddedU256 r{};
    for (size_t i = 0; i < 4; i += hn::Lanes(D())) {
        const hn::Vec<D> a = hn::LoadU(D(), &u.limbs[o + i]);
        const hn::Vec<D> b = hn::LoadU(D(), &u.limbs[o + i + 1]);
        hn::Store(ShiftRightSame(a, s) | (ShiftLeftSame(b, sinv) & carry_mask), D(),
                  &r.limbs[i]);
    }

    return r;
}

void run(std::string_view buf, aoc::Answer &answer)
{
    auto lines = split_lines(buf);
    const size_t rows = lines.size();
    const size_t cols = lines[0].size();
    ASSERT(rows == cols);
    ASSERT(cols < 256);

    std::vector<PaddedU256> row(rows);
    std::vector<PaddedU256> col(cols);

    // Store the main diagonal halfway to allow indexing from it with ±1, ...
    std::vector<PaddedU256> diag_buffer(rows + cols);
    PaddedU256 *diag = &diag_buffer[cols];

    std::vector<std::pair<uint16_t, uint16_t>> trees;
    trees.reserve(rows * cols / 2);

    for (size_t i = 0; i < rows; ++i)
        for (size_t j = 0; j < cols; ++j)
            if (lines[i][j] == '#')
                trees.emplace_back(i, j);

    for (auto [i, j] : trees) {
        row[i].limbs[j / 64] |= UINT64_C(1) << (j % 64);
        col[j].limbs[i / 64] |= UINT64_C(1) << (i % 64);
        const size_t m = (i + j) / 2;
        diag[j - i].limbs[m / 64] |= UINT64_C(1) << (m % 64);
    }

    alignas(32) std::array<uint64_t, 4> n_straight_vec{};
    alignas(32) std::array<uint64_t, 4> n_skewed_vec{};

    // The general idea: fix a top-left candidate corner square at (i,j) along
    // with a skew (i.e. how many steps a square is rotated clockwise).
    //
    // By checking the appropriate row, column, and diagonal as determined by
    // the skew, we can count how many distinct sizes of squares with that skew
    // that (i,j) is the top-left corner of with just bitwise operations on a
    // 256-bit mask and accumulating a population count of each such mask.
    //
    // This design yields an inner loop that can be vectorized and is virtually
    // branchless. The downside is that checking all (i, j, skew) tuples is a
    // lot of redundant work, with something like ~97% of candidates having a
    // popcount of 0 and not contributing anything to the solution, but the raw
    // IPC and vectorization apparently makes up for it, since it's faster than
    // other cleverer approaches that I tried.
    for (auto [i, j] : trees) {
        auto count_with_skew = [&](size_t skew, std::array<uint64_t, 4> &counts) {
            // In each of the three masks below, bit k is set iff there is a
            // corresponding corner of a square of size k+1 in that direction
            // (right/below/diag). +1 to shift out the top-left corner to avoid
            // counting it as a square of size 0.
            const PaddedU256 r = shr(row[i + skew], j + 1);
            const PaddedU256 b = shr(col[j - skew], i + 1);
            const PaddedU256 d = shr(diag[j - i - 2 * skew], (i + j) / 2 + 1);

            for (size_t i = 0; i < counts.size(); i += hn::Lanes(D())) {
                const hn::Vec<D> vr = hn::Load(D(), &r.limbs[i]);
                const hn::Vec<D> vb = hn::Load(D(), &b.limbs[i]);
                const hn::Vec<D> vd = hn::Load(D(), &d.limbs[i]);
                const hn::Vec<D> valid = vr & vb & vd;
                auto n = hn::Load(D(), &counts[i]);
                hn::Store(n + hn::PopulationCount(valid), D(), &counts[i]);
            }
        };

        count_with_skew(0, n_straight_vec);
        for (size_t skew = 1; skew <= std::min<size_t>(j, cols - i - 1); ++skew)
            count_with_skew(skew, n_skewed_vec);
    }

    const auto n_straight = std::ranges::fold_left(n_straight_vec, 0, λab(a + b));
    const auto n_skewed = std::ranges::fold_left(n_skewed_vec, 0, λab(a + b));
    answer.add(n_straight);
    answer.add(n_straight + n_skewed);
}
AOC_REGISTER_SOLVER(2026, 3, run);

}
