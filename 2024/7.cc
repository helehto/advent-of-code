#include <aoc/base.h>
#include <aoc/macros.h>
#include <aoc/math.h>
#include <aoc/small_vector.h>
#include <aoc/string.h>
#include <aoc/thread_pool.h>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace aoc_2024_7 {

template <int Part>
constexpr bool solve(int64_t rhs, const int64_t *operands, size_t n)
{
    // We search backwards from the goal, turning the operations specified in
    // the problem into their inverses and applying them to the right-hand side
    // of the equation instead. For addition this turns into a straightforward
    // subtraction.
    //
    // On the other hand, for multiplication and concatenation, this turns into
    // a division and strip-equal-suffix operation, respectively. These are
    // only applicable if the current rhs is producible by the original mul or
    // concat operation. This gives a divisibility/suffix check that prunes a
    // huge part of the search space as compared to brute-forcing forwards from
    // 0 to the goal.
    //
    // After running out of operands, a solution exists iff the right-hand side
    // is zero, i.e. the original operations could have produced the original
    // goal from 0.
    if (n == 0) [[unlikely]]
        return rhs == 0;

    const auto k = operands[n - 1];
    if (rhs < k) [[unlikely]]
        return false;

    // x || k ~ rhs' || k: cut the base-10 suffix `k` from the right-hand side.
    if constexpr (Part == 2) {
        const int64_t p = pow10i[digit_count_base10(k)];
        if (rhs % p == k && solve<Part>(rhs / p, operands, n - 1))
            return true;
    }

    // x * k ~ rhs' * k: divide out `k` from the right-hand side.
    if (rhs % k == 0 && solve<Part>(rhs / k, operands, n - 1))
        return true;

    // x + k ~ rhs' + k: subtract `k` from the right-hand side (always valid).
    return solve<Part>(rhs - k, operands, n - 1);
}

void run(std::string_view buf, aoc::Answer &answer)
{
    ThreadPool &pool = ThreadPool::get();
    auto lines = split_lines(buf);

    std::atomic_int64_t global_s1 = 0;
    std::atomic_int64_t global_s2 = 0;
    pool.for_each_slice(lines, [&](auto span) {
        int64_t s1 = 0;
        int64_t s2 = 0;
        small_vector<int64_t, 16> nums;
        for (std::string_view line : span) {
            find_numbers(line, nums);

            for (int64_t n : nums)
                DEBUG_ASSERT_MSG(n > 0, "Non-positive number {} in input?", n);

            // Most lines in my input are valid for part 1. Since part 2 just
            // adds an extra operation, those are valid for part 2 also.
            if (solve<1>(nums[0], &nums[1], nums.size() - 1)) {
                s1 += nums[0];
                s2 += nums[0];
            } else if (solve<2>(nums[0], &nums[1], nums.size() - 1)) {
                s2 += nums[0];
            }
        }
        global_s1.fetch_add(s1, std::memory_order_relaxed);
        global_s2.fetch_add(s2, std::memory_order_relaxed);
    });

    answer.add(global_s1.load(std::memory_order_relaxed));
    answer.add(global_s2.load(std::memory_order_relaxed));
}
AOC_REGISTER_SOLVER(2024, 7, run);

}
