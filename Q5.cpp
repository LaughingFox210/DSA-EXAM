// Question Five - Relief truck loading: 0/1 knapsack by dynamic programming (C++17)
// Build: g++ -std=c++17 -Wall -Wextra -Wpedantic -g -fsanitize=address,undefined Q5.cpp -o Q5
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

struct Consignment {
    std::string name;
    int weight;          // tonnes (whole numbers)
    long long value;     // relief points
};

struct KnapsackResult {
    long long best = 0;                               // maximum total value
    std::vector<std::size_t> chosen;                  // indices of consignments to load (ascending)
    std::vector<std::vector<long long>> table;        // table[i][w], i = 0..n, w = 0..capacity
};

// V(i,w) = best value using only the first i consignments with capacity w
//   V(0,w) = 0 ;  V(i,0) = 0 for positive weights
//   V(i,w) = V(i-1,w)                                     if weight_i > w
//   V(i,w) = max( V(i-1,w), value_i + V(i-1,w-weight_i) ) otherwise
// Time O(n*W), space O(n*W) (the full table is kept so the load can be recovered).
KnapsackResult solveKnapsack(const std::vector<Consignment>& items, int capacity) {
    if (capacity < 0) throw std::invalid_argument("capacity must not be negative");
    for (const auto& c : items)
        if (c.weight < 0) throw std::invalid_argument("weight of " + c.name + " must not be negative");

    const std::size_t n = items.size();
    const std::size_t W = static_cast<std::size_t>(capacity);
    KnapsackResult res;
    res.table.assign(n + 1, std::vector<long long>(W + 1, 0));    // row 0 and column 0 start at 0

    for (std::size_t i = 1; i <= n; ++i) {
        const std::size_t wi = static_cast<std::size_t>(items[i - 1].weight);
        const long long vi = items[i - 1].value;
        for (std::size_t w = 0; w <= W; ++w) {
            long long skip = res.table[i - 1][w];
            if (wi > w) { res.table[i][w] = skip; continue; }     // heavier than the remaining room (or the truck)
            long long take = vi + res.table[i - 1][w - wi];
            res.table[i][w] = std::max(skip, take);
        }
    }
    res.best = res.table[n][W];

    // Walk back: if the value changed when item i was added, item i was loaded.
    std::size_t w = W;
    for (std::size_t i = n; i >= 1; --i) {
        if (res.table[i][w] != res.table[i - 1][w]) {
            res.chosen.push_back(i - 1);
            w -= static_cast<std::size_t>(items[i - 1].weight);
        }
    }
    std::reverse(res.chosen.begin(), res.chosen.end());
    return res;
}

// ---- greedy by value per tonne (for part (b) comparison only) ----
static long long greedy01(std::vector<Consignment> items, int capacity, std::vector<std::string>& loaded) {
    std::stable_sort(items.begin(), items.end(), [](const Consignment& a, const Consignment& b) {
        return a.value * b.weight > b.value * a.weight;            // compare ratios without division
    });
    long long total = 0; int room = capacity;
    for (const auto& c : items)
        if (c.weight <= room) { room -= c.weight; total += c.value; loaded.push_back(c.name); }
    return total;
}
static double greedyFractional(std::vector<Consignment> items, int capacity) {
    std::stable_sort(items.begin(), items.end(), [](const Consignment& a, const Consignment& b) {
        return a.value * b.weight > b.value * a.weight;
    });
    double total = 0, room = capacity;
    for (const auto& c : items) {
        if (room <= 0) break;
        double take = std::min<double>(room, c.weight);
        total += c.value * (take / c.weight);
        room -= take;
    }
    return total;
}

static int failures = 0;
#define CHECK(cond, msg) do { bool ok_ = (cond); \
    std::cout << (ok_ ? "  PASS  " : "  FAIL  ") << msg << "\n"; if (!ok_) ++failures; } while (0)

static std::string names(const std::vector<Consignment>& items, const std::vector<std::size_t>& idx) {
    std::string s;
    for (std::size_t k = 0; k < idx.size(); ++k) s += (k ? "+" : "") + items[idx[k]].name;
    return s.empty() ? "(nothing)" : s;
}

int main() {
    std::vector<Consignment> items = {{"A", 6, 30}, {"B", 3, 14}, {"C", 4, 16}, {"D", 2, 9}};
    auto r = solveKnapsack(items, 10);

    std::cout << "== DP table V(i,w): rows = consignments added, columns = capacity 0..10 ==\n";
    std::cout << "        ";
    for (int w = 0; w <= 10; ++w) std::cout << std::setw(4) << w;
    std::cout << "\n";
    for (std::size_t i = 0; i <= items.size(); ++i) {
        std::cout << "  " << std::setw(6) << (i == 0 ? std::string("none") : "+" + items[i - 1].name);
        for (int w = 0; w <= 10; ++w) std::cout << std::setw(4) << r.table[i][w];
        std::cout << "\n";
    }
    long long loadedWeight = 0;
    for (auto k : r.chosen) loadedWeight += items[k].weight;
    std::cout << "Best value = " << r.best << ", load = " << names(items, r.chosen)
              << ", weight = " << loadedWeight << " t\n";

    std::vector<std::string> g;
    long long gv = greedy01(items, 10, g);
    std::cout << "Greedy 0/1 by value per tonne loads ";
    for (auto& s : g) std::cout << s << " ";
    std::cout << "for value " << gv << "; fractional greedy = " << greedyFractional(items, 10) << "\n";

    std::cout << "\n== Tests ==\n";
    CHECK(r.best == 46 && names(items, r.chosen) == "A+C", "given example: A+C, value 46");
    CHECK(gv == 44, "greedy 0/1 only reaches 44 (not optimal)");
    CHECK(greedyFractional(items, 10) == 48.5, "fractional greedy reaches 48.5");
    {
        std::vector<Consignment> t = items;
        t.push_back({"HEAVY", 12, 100});
        auto x = solveKnapsack(t, 10);
        CHECK(x.best == 46 && names(t, x.chosen) == "A+C", "12 t consignment (value 100) is never loaded; still 46");
    }
    CHECK(solveKnapsack(items, 0).best == 0 && solveKnapsack(items, 0).chosen.empty(), "capacity 0 -> value 0, nothing loaded");
    CHECK(solveKnapsack({}, 10).best == 0, "no consignments -> value 0");
    CHECK(solveKnapsack(items, 1).best == 0, "capacity 1 t is smaller than every consignment -> 0");
    {
        auto x = solveKnapsack(items, 100);
        CHECK(x.best == 69 && x.chosen.size() == 4, "capacity 100 -> all four loaded, value 69");
    }
    {
        std::vector<Consignment> t = {{"X", 5, 10}, {"Y", 5, 10}, {"Z", 10, 20}};
        CHECK(solveKnapsack(t, 10).best == 20, "tie case: value 20 whichever optimal load is returned");
    }
    {
        bool thrown = false;
        try { solveKnapsack(items, -1); } catch (const std::invalid_argument&) { thrown = true; }
        CHECK(thrown, "negative capacity is rejected");
    }
    {
        std::vector<Consignment> big;
        unsigned seed = 7;
        auto rnd = [&seed]() { seed = seed * 1103515245u + 12345u; return (seed >> 16) & 0x7fff; };
        for (int i = 0; i < 200; ++i)
            big.push_back({"c" + std::to_string(i), static_cast<int>(100 + rnd() % 2000), static_cast<long long>(10 + rnd() % 500)});
        auto x = solveKnapsack(big, 10000);
        long long wsum = 0, vsum = 0;
        for (auto k : x.chosen) { wsum += big[k].weight; vsum += big[k].value; }
        std::cout << "  (200 items, W=10000: table cells = " << x.table.size() * x.table[0].size() << ", best = " << x.best << ")\n";
        CHECK(wsum <= 10000 && vsum == x.best, "large case: load fits the truck and its value equals the table optimum");
    }
    std::cout << (failures ? "\nSOME TESTS FAILED\n" : "\nALL TESTS PASSED\n");
    return failures ? 1 : 0;
}
