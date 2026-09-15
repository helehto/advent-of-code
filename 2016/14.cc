#include <algorithm>
#include <aoc/base.h>
#include <aoc/inplace_vector.h>
#include <aoc/macros.h>
#include <aoc/md5.h>
#include <aoc/thread_pool.h>
#include <array>
#include <atomic>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <hwy/base.h>
#include <mutex>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

namespace aoc_2016_14 {

namespace hn = hwy::HWY_NAMESPACE;

struct InterestingHash {
    uint32_t index;
    char x3;
    char x5;
};

/// Check for the first consecutive triple and quintuple in a 32-character hash.
constexpr std::pair<char, char> check_x3_x5(std::span<const char, 32> h)
{
    char x3 = '\0', x5 = '\0';
    for (size_t j = 1, run = 1; j < 32; ++j) {
        run = h[j] == h[j - 1] ? run + 1 : 1;
        if (run == 3 && !x3)
            x3 = h[j];
        else if (run == 5 && !x5)
            x5 = h[j];
    }
    return {x3, x5};
}

static void write_interleaved_hex(md5::VecT r, uint32_t *out)
{
    using B = hn::ScalableTag<uint8_t>;
    constexpr B b;

    const hn::Vec<B> bytes = hn::BitCast(b, r);
    const hn::Vec<B> indices =
        hn::Dup128VecFromValues(b, 0, 0, 1, 1, 4, 4, 5, 5, 8, 8, 9, 9, 12, 12, 13, 13);
    const hn::Vec<B> hex =
        hn::Dup128VecFromValues(b, '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a',
                                'b', 'c', 'd', 'e', 'f');
    const hn::Vec<B> nibble_mask = hn::Set(b, 0xf);

    auto write = [&](int offset, uint32_t *dst) {
        const hn::Vec<B> idx = indices + hn::Set(b, offset);
        const hn::Vec<B> pairs = hn::TableLookupBytes(bytes, idx);
        const hn::Vec<B> lo = pairs & nibble_mask;
        const hn::Vec<B> nibbles = hn::OddEven(lo, hn::ShiftRight<4>(pairs));
        hn::Store(hn::BitCast(md5::d, hn::TableLookupBytes(hex, nibbles)), md5::d, dst);
    };
    write(0, out);
    write(2, out + md5::max_lanes);
}

static void write_interleaved_hex4(md5::Vec4T r, uint32_t *out)
{
    write_interleaved_hex(hn::Get4<0>(r), out + 0 * md5::max_lanes);
    write_interleaved_hex(hn::Get4<1>(r), out + 2 * md5::max_lanes);
    write_interleaved_hex(hn::Get4<2>(r), out + 4 * md5::max_lanes);
    write_interleaved_hex(hn::Get4<3>(r), out + 6 * md5::max_lanes);
}

static void write_hex(char (&HWY_RESTRICT out)[md5::max_lanes][32], const md5::Vec4T r)
{
    HWY_ALIGN_MAX uint32_t hex[8][md5::max_lanes];
    write_interleaved_hex4(r, &hex[0][0]);

    static_assert(std::endian::native == std::endian::little);
    for (size_t i = 0; i < md5::lanes(); i++)
        for (size_t j = 0; j < 8; j++)
            memcpy(&out[i][4 * j], &hex[j][i], 4);
}

template <size_t N>
static void write_suffixes(md5::SequentialBlocksN<N> &messages,
                           std::string_view prefix,
                           uint32_t first)
{
    std::array<uint32_t, N * md5::max_lanes> lengths;
    for (size_t i = 0; i < N; ++i) {
        for (size_t j = 0; j < md5::lanes(); ++j) {
            char *p = messages.data[i * md5::max_lanes + j];
            char *q = md5::to_chars(p + prefix.size(), first + i * md5::lanes() + j);
            lengths[i * md5::max_lanes + j] = q - p;
        }
    }
    md5::prepare_final_blocks(messages, lengths);
}

static int solve1(std::string_view prefix)
{
    auto messages = md5::SequentialBlocksN<1>::splat(prefix);
    std::vector<InterestingHash> ih;

    uint32_t n = 0;
    size_t keys_found = 0;
    for (size_t i = 0;; i++) {
        while (ih.size() <= i || ih.back().index <= ih[i].index + 1000) {
            write_suffixes(messages, prefix, n);
            char hex[md5::max_lanes][32];
            write_hex(hex, md5::hash_block(messages));
            for (size_t j = 0; j < md5::lanes(); ++j, ++n)
                if (auto [x3, x5] = check_x3_x5(hex[j]); x3 || x5)
                    ih.emplace_back(n, x3, x5);
        }

        const InterestingHash &a = ih[i];
        for (const InterestingHash &b : std::span(ih).subspan(i + 1)) {
            if (b.index > a.index + 1000)
                break;
            if (a.x3 == b.x5) {
                if (++keys_found == 64)
                    return a.index;
                break;
            }
        }
    }
}

template <size_t N>
static void md5_stretch(md5::InterleavedBlocksN<N> &interleaved)
{
    auto sink = [&interleaved] [[gnu::always_inline, gnu::flatten]] (auto... hashes) {
        size_t i = 0;
        ((write_interleaved_hex4(hashes, &interleaved.data[i++][0][0])), ...);
    };
    md5::hash_block(interleaved, md5::initial_state(), sink);
}

static int solve2(std::string_view prefix)
{
    constexpr size_t N =
        sizeof(md5::InterleavedBlocks::data) / sizeof(md5::InterleavedBlocks::data[0]);
    constexpr size_t batch_size = N * md5::max_lanes;

    ThreadPool &pool = ThreadPool::get();
    std::mutex mutex;
    std::atomic<uint32_t> next_index = 0;
    std::atomic<bool> done = false;
    std::vector<InterestingHash> hashes;
    std::vector<uint8_t> batch_done;
    uint32_t complete = 0;
    uint32_t scanned = 0;
    size_t keys_found = 0;
    int answer = 0;

    auto commit = [&](uint32_t batch, std::span<const InterestingHash> ih) {
        std::scoped_lock lock(mutex);
        const size_t old_size = hashes.size();
        hashes.insert(hashes.end(), ih.begin(), ih.end());
        std::ranges::inplace_merge(hashes, hashes.begin() + old_size, {}, λa(a.index));

        if (batch_done.size() <= batch)
            batch_done.resize(batch + 1);
        batch_done[batch] = true;
        while (complete < batch_done.size() && batch_done[complete])
            ++complete;

        const uint32_t frontier = complete * batch_size;
        if (frontier <= scanned + 1000)
            return false;

        size_t i =
            std::ranges::lower_bound(hashes, scanned, {}, λa(a.index)) - hashes.begin();
        for (; i < hashes.size() && hashes[i].index + 1000 < frontier; ++i) {
            const InterestingHash &a = hashes[i];
            scanned = a.index + 1;
            for (const InterestingHash &b : std::span(hashes).subspan(i + 1)) {
                if (b.index > a.index + 1000)
                    break;
                if (a.x3 == b.x5) {
                    if (++keys_found == 64) {
                        answer = a.index;
                        done.store(true, std::memory_order_release);
                        return true;
                    }
                    break;
                }
            }
        }
        return false;
    };

    pool.for_each_thread([&](size_t) {
        auto messages = md5::SequentialBlocks::splat(prefix);
        HWY_ALIGN_MAX md5::InterleavedBlocksN<N> interleaved{};

        auto sift_hashes = [&](uint32_t first) {
            inplace_vector<InterestingHash, batch_size> buffer;

            // Set up, interleave and run the first iteration separately. This
            // allows for inserting the 0x80 byte, the bit length, and zeroing
            // the rest of the blocks _once_ before running the remaining 2016
            // iterations.
            write_suffixes(messages, prefix, first);
            interleaved = interleave(messages);
            md5_stretch(interleaved);

            for (size_t i = 0; i < N; ++i) {
                using md5::d;
                hn::Store(hn::Set(d, 0x80), d, interleaved.data[i][8]);
                hn::Store(hn::Zero(d), d, interleaved.data[i][9]);
                hn::Store(hn::Zero(d), d, interleaved.data[i][10]);
                hn::Store(hn::Zero(d), d, interleaved.data[i][11]);
                hn::Store(hn::Zero(d), d, interleaved.data[i][12]);
                hn::Store(hn::Zero(d), d, interleaved.data[i][13]);
                hn::Store(hn::Set(d, 0x100), d, interleaved.data[i][14]);
                hn::Store(hn::Zero(d), d, interleaved.data[i][15]);
            }

            for (int i = 1; i < 2017; ++i) {
                if (done.load(std::memory_order_relaxed))
                    return buffer;
                md5_stretch(interleaved);
            }

            for (size_t i = 0; i < N; ++i)
                for (size_t j = 0; j < md5::lanes(); ++j) {
                    char hex[32];
                    for (size_t w = 0; w < 8; ++w)
                        memcpy(&hex[4 * w], &interleaved.data[i][w][j], 4);
                    if (auto [x3, x5] = check_x3_x5(hex); x3 || x5)
                        buffer.emplace_back(first + i * md5::max_lanes + j, x3, x5);
                }

            return buffer;
        };

        while (true) {
            uint32_t first = next_index.fetch_add(batch_size, std::memory_order_relaxed);
            auto ih = sift_hashes(first);
            if (done.load(std::memory_order_acquire) || commit(first / batch_size, ih))
                break;
        }
    });

    return answer;
}

void run(std::string_view buf, aoc::Answer &answer)
{
    answer.add(solve1(buf));
    answer.add(solve2(buf));
}
AOC_REGISTER_SOLVER(2016, 14, run);

}
