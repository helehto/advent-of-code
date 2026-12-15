#include <algorithm>
#include <aoc/base.h>
#include <aoc/macros.h>
#include <aoc/string.h>
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string_view>

namespace aoc_2026_4 {

constexpr size_t search(std::span<const uint8_t> s)
{
    auto check_offset = [&](size_t start, size_t len) {
        uint8_t acc = 0b111111;
        for (size_t i = start; i < s.size(); i += len) {
            acc &= s[i];
            if (acc == 0)
                break;
        }
        return acc;
    };

    auto check_len = [&](size_t len) {
        for (size_t i = 0; i < len; ++i)
            if (check_offset(i, len) == 0)
                return false;

        return true;
    };

    for (size_t len = 1; len < s.size(); ++len)
        if (check_len(len))
            return len;

    return s.size();
}

static constexpr std::array<uint8_t, 256> char_masks = [] {
    std::array<uint8_t, 256> x{};
    x['?'] = 0b111111;
    x['r'] = 0b000001;
    x['o'] = 0b000010;
    x['y'] = 0b000100;
    x['g'] = 0b001000;
    x['b'] = 0b010000;
    x['v'] = 0b100000;
    return x;
}();

void run(std::string_view buf, aoc::Answer &answer)
{
    auto merged = std::make_unique_for_overwrite<uint8_t[]>(buf.size());
    uint8_t *p = merged.get();

    int sum = 0;
    split(buf, '\n', [&](std::string_view line) {
        std::ranges::transform(line, p, λa(char_masks[static_cast<size_t>(a)]));
        sum += search(std::span(p, line.size()));
        p += line.size();
    });
    answer.add(sum);
    answer.add(search(std::span(merged.get(), p - merged.get())));
}
AOC_REGISTER_SOLVER(2026, 4, run);

}
