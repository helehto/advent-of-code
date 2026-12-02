#include <algorithm>
#include <aoc/base.h>
#include <aoc/macros.h>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <utility>
#include <vector>

namespace aoc_2026_1 {

static std::vector<uint32_t> parse_input(std::string_view buf)
{
    const size_t n = (buf.size() + 1) / 4;
    std::vector<uint32_t> result(n);

    // We assume that the input is a sequence of 3-digit numbers separated by a
    // single character. This allows for the simplified loop below which gets
    // autovectorized by GCC.
    for (size_t i = 0; i < n; ++i) {
        const auto c0 = static_cast<uint32_t>(buf[4 * i + 0]) - '0';
        const auto c1 = static_cast<uint32_t>(buf[4 * i + 1]) - '0';
        const auto c2 = static_cast<uint32_t>(buf[4 * i + 2]) - '0';
        DEBUG_ASSERT(c0 <= 9 && c1 <= 9 && c2 <= 9);
        result[i] = c0 * 100 + c1 * 10 + c2;
    }

    return result;
}

void run(std::string_view buf, aoc::Answer &answer)
{
    std::vector<uint32_t> nums = parse_input(buf);

    std::vector<std::pair<uint16_t, uint16_t>> v(1000);
    for (size_t i = 0; i < v.size(); ++i)
        v[i] = {i, 0};
    for (auto n : nums)
        v[n].second++;
    erase_if(v, λa(a.second == 0));
    ASSERT(v.size() >= 3);

    std::ranges::partial_sort(v, v.begin() + 3, {}, λa(-a.second));
    answer.add(v[0].first * v[1].first * v[2].first);

    std::ranges::partial_sort(v, v.begin() + 3, {}, λa(a.second));
    answer.add(v[0].first * v[1].first * v[2].first);
}
AOC_REGISTER_SOLVER(2026, 1, run);

}
