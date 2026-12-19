#include <algorithm>
#include <aoc/base.h>
#include <aoc/inplace_vector.h>
#include <aoc/macros.h>
#include <aoc/small_vector.h>
#include <aoc/string.h>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace aoc_2026_6 {

void run(std::string_view buf, aoc::Answer &answer)
{
    small_vector<uint16_t> nums;
    std::vector<std::array<uint16_t, 4>> edges(2027);
    std::array<uint8_t, 2027> outdegrees{};

    split(buf, '\n', [&](std::string_view line) {
        find_numbers(line, nums);
        for (size_t i = 1; i < nums.size(); ++i) {
            ASSERT(nums[0] < edges.size());
            ASSERT(nums[i] < edges.size());
            ASSERT(outdegrees[nums[0]] < 4);
            ASSERT(outdegrees[nums[i]] < 4);
            edges[nums[0]][outdegrees[nums[0]]++] = nums[i];
            edges[nums[i]][outdegrees[nums[i]]++] = nums[0];
        }
    });

    const size_t n_unique_nodes = outdegrees.size() - std::ranges::count(outdegrees, 0);
    const int n = std::sqrt(n_unique_nodes);
    ASSERT(n * n == n_unique_nodes);

    inplace_vector<uint16_t, 4> corners;
    for (size_t u = 0; u < outdegrees.size(); ++u)
        if (outdegrees[u] == 2)
            ASSERT(corners.try_push_back(u));
    ASSERT(corners.size() == 4);

    std::vector<uint16_t> queue;
    queue.reserve(n * n);

    auto bfs = [&](uint16_t start) {
        std::vector<int16_t> dist(2027, -1);
        queue = {start};
        dist[start] = 0;

        for (size_t i = 0; i < queue.size(); ++i) {
            const auto u = queue[i];
            for (const auto v : std::span(edges[u].data(), outdegrees[u])) {
                if (dist[v] < 0) {
                    dist[v] = dist[u] + 1;
                    queue.push_back(v);
                }
            }
        }

        return dist;
    };

    // A neat trick: given that the nodes form a square grid, BFS from two
    // adjacent corners c₀ and c₁ yields a unique coordinate (d(c₀,·), d(c₁,·))
    // for each node.
    //
    // Assign two adjacent corners to be the top left and right nodes in the
    // grid: c₀ = (0,0) and c₁ = (0,n-1). The affine transform will orient
    // everything properly anyway for the fixed positions of nodes 1, 2 and 3
    // given in the problem, so this choice is more or less arbitrary.
    //
    // Then, for a node u = (x,y):
    //
    //     d(c₀, u) = x + y
    //     d(c₁, u) = (n - 1 - x) + y
    //
    // and so:
    //
    //     x = (d(c₀, u) - d(c₁, u) - n - 1) / 2
    //     y = d(c₀, u) - x.
    //
    const auto d0 = bfs(corners[0]);
    const auto d1 = bfs(d0[corners[1]] == n - 1 ? corners[1] : corners[2]);

    auto coord = [&](int u) {
        const int x = (d0[u] - d1[u] + n - 1) / 2;
        const int y = d0[u] - x;
        return std::pair(x, y);
    };

    auto search = [&] {
        const auto [x1, y1] = coord(1);
        const auto [x2, y2] = coord(2);
        const auto [x3, y3] = coord(3);

        static constexpr int transforms[][4] = {
            {1, 0, 0, 1}, {1, 0, 0, -1}, {-1, 0, 0, 1}, {-1, 0, 0, -1},
            {0, 1, 1, 0}, {0, 1, -1, 0}, {0, -1, 1, 0}, {0, -1, -1, 0},
        };
        for (const auto &[xx, xy, yx, yy] : transforms) {
            auto tx1 = 47 - xx * x1 - xy * y1;
            auto ty1 = 30 - yx * x1 - yy * y1;
            auto tx2 = 29 - xx * x2 - xy * y2;
            auto ty2 = 59 - yx * x2 - yy * y2;
            auto tx3 = 56 - xx * x3 - xy * y3;
            auto ty3 = 35 - yx * x3 - yy * y3;
            if (tx1 == tx2 && ty1 == ty2 && tx1 == tx3 && ty1 == ty3)
                return std::tuple(xx, xy, yx, yy, tx1, ty1);
        }

        ASSERT_MSG(false, "No solution found!?");
    };

    auto [xx, xy, yx, yy, tx, ty] = search();
    for (size_t u = 0; u < d0.size(); ++u) {
        if (const auto [x, y] = coord(u); d0[u] >= 0 && x == n / 2 && y == n / 2) {
            answer.add(u);
            break;
        }
    }

    const auto [x, y] = coord(2026);
    answer.add_formatted("{},{}", xx * x + xy * y + tx, yx * x + yy * y + ty);
}
AOC_REGISTER_SOLVER(2026, 6, run);

}
