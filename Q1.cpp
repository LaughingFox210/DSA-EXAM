// Question One - Market vendor ranking (C++17)
// Build: g++ -std=c++17 -Wall -Wextra -Wpedantic -g -fsanitize=address,undefined Q1.cpp -o Q1
#include <cstddef>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

struct Vendor {
    int id;
    std::string name;
    int dues;  // thousands of shillings
};

// ---------------------------------------------------------------------------
// Stable top-down merge sort written from scratch (no std::sort / stable_sort).
// `before(a, b)` is a STRICT ordering: true when a must come before b.
// Stability: on a tie the element from the LEFT half is taken, because the right
// element is taken only when it is strictly before the left one.
// Time O(n log n) in every case; extra space O(n) buffer + O(log n) recursion.
// ---------------------------------------------------------------------------
namespace detail {
template <typename T, typename Before>
void sortRange(std::vector<T>& v, std::vector<T>& buf, std::size_t lo, std::size_t hi,
               Before before, std::size_t* comparisons) {
    if (hi - lo < 2) return;                 // 0 or 1 element: already sorted
    const std::size_t mid = lo + (hi - lo) / 2;
    sortRange(v, buf, lo, mid, before, comparisons);
    sortRange(v, buf, mid, hi, before, comparisons);
    std::size_t i = lo, j = mid, k = lo;
    while (i < mid && j < hi) {
        if (comparisons) ++*comparisons;
        if (before(v[j], v[i])) buf[k++] = v[j++];   // right strictly first
        else                    buf[k++] = v[i++];   // tie -> left (keeps stability)
    }
    while (i < mid) buf[k++] = v[i++];
    while (j < hi)  buf[k++] = v[j++];
    for (std::size_t t = lo; t < hi; ++t) v[t] = buf[t];
}
}  // namespace detail

template <typename T, typename Before>
void mergeSort(std::vector<T>& v, Before before, std::size_t* comparisons = nullptr) {
    if (v.size() < 2) return;                // empty / single record: nothing to do
    std::vector<T> buf(v.size());
    detail::sortRange(v, buf, 0, v.size(), before, comparisons);
}

// ---------------------------------------------------------------------------
// Register: records are kept in ARRIVAL (payment) order in a std::vector, which
// is exactly the order stability must preserve. Ranking returns a sorted copy.
// Look-up by ID uses a second vector sorted by ID and a hand-written binary
// search (IDs are assumed unique).
// ---------------------------------------------------------------------------
class VendorRegister {
public:
    void add(Vendor v) { records_.push_back(std::move(v)); indexValid_ = false; }
    bool empty() const { return records_.empty(); }
    std::size_t size() const { return records_.size(); }

    // Highest dues first; equal dues keep payment order.
    std::vector<Vendor> rankByDues(std::size_t* comparisons = nullptr) const {
        std::vector<Vendor> ranked = records_;
        mergeSort(ranked, [](const Vendor& a, const Vendor& b) { return a.dues > b.dues; },
                  comparisons);
        return ranked;
    }

    // Binary search on the ID-sorted index. Returns nullptr if absent/empty.
    // The pointer stays valid until the next add().
    const Vendor* findById(int id) const {
        if (records_.empty()) return nullptr;
        if (!indexValid_) {
            byId_ = records_;
            mergeSort(byId_, [](const Vendor& a, const Vendor& b) { return a.id < b.id; });
            indexValid_ = true;
        }
        std::size_t lo = 0, hi = byId_.size();          // search in [lo, hi)
        while (lo < hi) {
            const std::size_t mid = lo + (hi - lo) / 2;
            if (byId_[mid].id == id) return &byId_[mid];
            if (byId_[mid].id < id) lo = mid + 1; else hi = mid;
        }
        return nullptr;
    }

private:
    std::vector<Vendor> records_;
    mutable std::vector<Vendor> byId_;
    mutable bool indexValid_ = false;
};

// ------------------------------ tests --------------------------------------
static int failures = 0;
#define CHECK(cond, msg) do { bool ok_ = (cond); \
    std::cout << (ok_ ? "  PASS  " : "  FAIL  ") << msg << "\n"; if (!ok_) ++failures; } while (0)

int main() {
    std::cout << "== Test 1: the eight checking records ==\n";
    VendorRegister reg;
    reg.add({1, "Akello", 45});  reg.add({2, "Babirye", 20});
    reg.add({3, "Ochieng", 35}); reg.add({4, "Dembe", 20});
    reg.add({5, "Ekwaru", 50});  reg.add({6, "Faith", 10});
    reg.add({7, "Gulu", 35});    reg.add({8, "Hassan", 15});
    std::size_t cmp = 0;
    auto ranked = reg.rankByDues(&cmp);
    for (std::size_t i = 0; i < ranked.size(); ++i)
        std::cout << "  " << i + 1 << ". " << ranked[i].name << " (" << ranked[i].dues << ")\n";
    const char* expect[] = {"Ekwaru", "Akello", "Ochieng", "Gulu", "Babirye", "Dembe", "Hassan", "Faith"};
    bool same = ranked.size() == 8;
    for (std::size_t i = 0; same && i < 8; ++i) same = ranked[i].name == expect[i];
    CHECK(same, "ranking matches hand trace (ties: Ochieng before Gulu, Babirye before Dembe)");
    std::cout << "  comparisons made = " << cmp << "\n";
    CHECK(cmp == 16, "16 comparisons, as in the hand trace");

    std::cout << "== Test 2: binary search by ID ==\n";
    const Vendor* v = reg.findById(5);
    CHECK(v && v->name == "Ekwaru", "ID 5 -> Ekwaru");
    CHECK(reg.findById(1) && reg.findById(1)->name == "Akello", "first ID (1) found");
    CHECK(reg.findById(8) && reg.findById(8)->name == "Hassan", "last ID (8) found");
    CHECK(reg.findById(99) == nullptr, "absent ID 99 -> not found");
    CHECK(reg.findById(0) == nullptr, "ID below smallest -> not found");

    std::cout << "== Test 3: empty register ==\n";
    VendorRegister empty;
    CHECK(empty.rankByDues().empty(), "ranking an empty register returns an empty list");
    CHECK(empty.findById(1) == nullptr, "searching an empty register returns not found");

    std::cout << "== Test 4: single record ==\n";
    VendorRegister one; one.add({42, "Solo", 7});
    CHECK(one.rankByDues().size() == 1 && one.findById(42) != nullptr, "one record ranks and is found");

    std::cout << "== Test 5: 5000 vendors, stability and order ==\n";
    VendorRegister big;
    unsigned seed = 12345;
    auto rnd = [&seed]() { seed = seed * 1103515245u + 12345u; return (seed >> 16) & 0x7fff; };
    for (int i = 0; i < 5000; ++i)                      // id grows with arrival order
        big.add({1000 + 3 * i, "V" + std::to_string(i), static_cast<int>(rnd() % 101)});  // dues 0..100
    auto r = big.rankByDues();
    bool sortedDesc = true, stable = true;
    for (std::size_t i = 1; i < r.size(); ++i) {
        if (r[i - 1].dues < r[i].dues) sortedDesc = false;
        if (r[i - 1].dues == r[i].dues && r[i - 1].id > r[i].id) stable = false;  // id = arrival order
    }
    CHECK(r.size() == 5000, "all 5000 records kept");
    CHECK(sortedDesc, "dues are non-increasing");
    CHECK(stable, "equal dues stay in payment order");
    bool allFound = true;
    for (int i = 0; i < 5000; ++i) if (!big.findById(1000 + 3 * i)) allFound = false;
    CHECK(allFound, "binary search finds every one of the 5000 IDs");
    CHECK(big.findById(1001) == nullptr, "an ID between two real IDs is not found");

    std::cout << (failures ? "\nSOME TESTS FAILED\n" : "\nALL TESTS PASSED\n");
    return failures ? 1 : 0;
}
