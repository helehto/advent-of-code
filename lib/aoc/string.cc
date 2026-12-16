#include <algorithm>
#include <aoc/string.h>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <hwy/highway.h>
#include <string_view>
#include <vector>

namespace hn = hwy::HWY_NAMESPACE;

size_t split_char_mask(std::string_view s, char c, uint64_t &mask) noexcept
{
    using D = hn::ScalableTag<uint8_t>;
    constexpr D d;
    static_assert(hn::MaxLanes(d) <= 64);

    const hn::Vec<D> vsep = hn::Set(d, static_cast<uint8_t>(c));
    const size_t lanes = hn::Lanes(d);

    if (s.size() >= lanes) [[likely]] {
        mask = hn::BitsFromMask(
            d, hn::Eq(hn::LoadU(d, reinterpret_cast<const uint8_t *>(s.data())), vsep));
        return lanes;
    }

    const size_t n = s.size();
    std::array<uint8_t, hn::MaxLanes(d)> buffer{};
    memcpy(buffer.data(), s.data(), n);
    mask = hn::BitsFromMask(d, hn::Eq(hn::LoadU(d, buffer.data()), vsep));
    mask &= (uint64_t{1} << n) - 1;
    return n;
}

static size_t split(std::string_view s, std::string_view *out, char c) noexcept
{
    return split(s, c, [&out](std::string_view v) { *out++ = v; });
}

std::vector<std::string_view> &
split(std::string_view s, std::vector<std::string_view> &out, char c)
{
    out.clear();
    out.resize(std::count(s.begin(), s.end(), c) + 1);
    size_t n = split(s, out.data(), c);
    out.resize(n);
    return out;
}

std::vector<std::string_view> split_lines(std::string_view s)
{
    std::vector<std::string_view> lines;
    split(s, lines, '\n');
    return lines;
}
