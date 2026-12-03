#include <algorithm>
#include <aoc/base.h>
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace aoc_2026_2 {

static constexpr auto order = [] {
    std::array<uint8_t, 256> x{};
    x['r'] = 0;
    x['o'] = 1;
    x['y'] = 2;
    x['g'] = 3;
    x['b'] = 4;
    x['v'] = 5;
    return x;
}();

void run(std::string_view buf, aoc::Answer &answer)
{
    // Part 1:
    {
        ssize_t pos = 0;
        ssize_t i = 0;
        for (const uint8_t c : buf) {
            const int k = order[c];
            const ssize_t step = k - i + (k - i < 1 ? 6 : 0);
            pos += step;
            i = (i + step) % 6;
        }
        answer.add(pos);
    }

    // Part 2:
    {
        size_t pos = 0;
        for (const uint8_t c : {'r', 'v', 'b', 'g', 'y', 'o'})
            if (const auto n = std::ranges::count(buf, c))
                pos += (order[c] + 5 - pos % 6) % 6 + 1 + 6 * (n - 1);
        answer.add(pos);
    }
}
AOC_REGISTER_SOLVER(2026, 2, run);

}
