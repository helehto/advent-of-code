#include <algorithm>
#include <aoc/base.h>
#include <aoc/macros.h>
#include <aoc/small_vector.h>
#include <aoc/string.h>
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string_view>
#include <utility>

namespace aoc_2026_5 {

// Pre-computed replacement tables for digit pairs: [padded][from][to][x].
static constexpr auto replacement_table = [] {
    auto subst2 = [](uint8_t x, int from, int to) {
        auto d0 = x % 10;
        auto d1 = x / 10;
        return 10 * (d1 == from ? to : d1) + (d0 == from ? to : d0);
    };

    std::array<std::array<std::array<std::array<uint8_t, 100>, 2>, 10>, 10> result;
    for (int from = 0; from < 10; ++from)
        for (int to = 0; to < 10; ++to)
            for (int padded = 0; padded < 2; ++padded)
                for (int x = 0; x < 100; ++x)
                    result[from][to][padded][x] = (padded || x >= 10)
                                                      ? subst2(x, from, to)
                                                      : uint8_t(x == from ? to : x);

    return result;
}();

static constexpr auto oct = [] {
    std::array<uint16_t, 4096> table;
    for (size_t x = 0; x < table.size(); ++x) {
        auto o1 = x & 7;
        auto o2 = (x >> 3) & 7;
        auto o3 = (x >> 6) & 7;
        auto o4 = (x >> 9) & 7;
        auto o5 = (x >> 12) & 7;
        table[x] = o1 + 10 * o2 + 100 * o3 + 1000 * o4 + 10000 * o5;
    }
    return table;
}();

struct Ops {
    small_vector<uint32_t, 2> mul;
    small_vector<uint32_t, 2> append;
    small_vector<std::pair<uint8_t, uint8_t>, 2> replace;
    small_vector<uint32_t, 2> div;
    bool bksp = false;
    bool oct = false;

    // These are the constant divisors that I've seen in mine and other inputs.
    // Handle them specially to strength-reduce it to multiply+shift, but keep
    // the general-case `div` table around to still have the solver work for
    // other inputs.
    bool div2 = false;
    bool div3 = false;
};

static Ops parse_input(std::string_view buf)
{
    Ops ops;
    small_vector<uint32_t> n;

    auto parse_single = [&](std::string_view s) -> void {
        s = strip(s);
        if (s.empty())
            return;

        if (s == "[oct]") {
            ops.oct = true;
            return;
        }
        if (s == "[bksp]") {
            ops.bksp = true;
            return;
        }

        find_numbers(s, n);
        if (n.size() == 2)
            return (void)ops.replace.push_back({n[0], n[1]});

        ASSERT(n.size() == 1);
        if (s[1] == '*')
            return (void)ops.mul.push_back(n[0]);
        if (s[1] == '/') {
            if (n[0] == 2)
                ops.div2 = true;
            else if (n[0] == 3)
                ops.div3 = true;
            else
                ops.div.push_back(n[0]);
            return;
        }

        return (void)ops.append.push_back(n[0]);
    };

    split(buf, ' ', parse_single);
    return ops;
}

constexpr std::pair<uint64_t, uint64_t> search(const Ops &ops)
{
    std::array<uint8_t, 10000> seen{};
    auto queue = std::make_unique_for_overwrite<uint16_t[]>(10'000);
    auto *const begin = queue.get();
    auto *p = begin;
    auto *top = begin;
    *top++ = 0;
    seen[0] = 1;

    uint16_t *d3 = nullptr;

    auto expand = [&](size_t n) {
        if (!seen[n]) {
            seen[n] = 1;
            *top++ = n;
        }
    };

    for (size_t depth = 0;; ++depth) {
        std::span frontier(p, top);
        if (depth == 3)
            d3 = top;
        if (frontier.empty())
            break;
        p = top;

        for (const uint32_t factor : ops.mul) {
            const uint32_t bound = 10000 / factor;
            for (const uint32_t n : frontier)
                if (n < bound)
                    expand(n * factor);
        }

        for (const uint32_t digit : ops.append) {
            const uint32_t bound = (10000 - digit) / 10;
            for (const uint32_t n : frontier)
                if (n <= bound)
                    expand(n * 10 + digit);
        }

        for (const auto &[from, to] : ops.replace) {
            for (const uint32_t n : frontier) {
                auto &tab = replacement_table[from][to];
                if (n >= 100)
                    expand(100 * tab[0][n / 100] + tab[1][n % 100]);
                else
                    expand(tab[0][n % 100]);
            }
        }

        for (const uint32_t divisor : ops.div)
            for (const uint32_t n : frontier)
                expand(n / divisor);

        if (ops.div2)
            for (const uint32_t n : frontier)
                expand(n / 2);

        if (ops.div3)
            for (const uint32_t n : frontier)
                expand(n / 3);

        if (ops.oct)
            for (const uint32_t n : frontier)
                if (n < 4096)
                    expand(oct[n]);

        if (ops.bksp)
            for (const uint32_t n : frontier)
                expand(n / 10);
    }

    auto p1 = std::ranges::fold_left(std::span(begin, d3), UINT64_C(0), λab(a + b));
    auto rest = std::ranges::fold_left(std::span(d3, top), UINT64_C(0), λab(a + b));
    return {p1, p1 + rest};
}

void run(std::string_view buf, aoc::Answer &answer)
{
    auto ops = parse_input(buf);
    auto [a, b] = search(ops);
    answer.add(a);
    answer.add(b);
}
AOC_REGISTER_SOLVER(2026, 5, run);

}
