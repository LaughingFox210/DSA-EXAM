// Question Two (d) - trace driver and test plan for LinkedStack and RingQueue
// Build: g++ -std=c++17 -Wall -Wextra -Wpedantic -g -fsanitize=address,undefined Q2.cpp -o Q2
#include <iostream>
#include <string>
#include <vector>
#include "Q2_stack.h"
#include "Q2_queue.h"

static int failures = 0;
#define CHECK(cond, msg) do { bool ok_ = (cond); \
    std::cout << (ok_ ? "  PASS  " : "  FAIL  ") << msg << "\n"; if (!ok_) ++failures; } while (0)

static void showQ(const char* op, const RingQueue<std::string>& q, const char* note = "") {
    std::cout << "  " << op << " -> head=" << q.head() << " tail=" << q.tail() << " count=" << q.size()
              << " line=[";
    auto v = q.toVector();
    for (std::size_t i = 0; i < v.size(); ++i) std::cout << v[i] << (i + 1 < v.size() ? "," : "");
    std::cout << "] " << note << "\n";
}

int main() {
    using Boot = LinkedStack<std::string>;

    std::cout << "== Trace (b): luggage boot ==\n";
    {
        Boot boot;
        auto show = [&](const std::string& op, const std::string& removed = "") {
            std::cout << "  " << op << " -> bottom..top = ";
            boot.printBottomToTop(std::cout);
            if (!removed.empty()) std::cout << "  removed " << removed;
            std::cout << "\n";
        };
        boot.push("P1"); show("load P1");
        boot.push("P2"); show("load P2");
        boot.push("P3"); show("load P3");
        boot.push("P4"); show("load P4");
        { std::string r = boot.pop(); show("unload", r); }
        { std::string r = boot.pop(); show("unload", r); }
        boot.push("P5"); show("load P5");
    }

    std::cout << "== Trace (b): boarding line, capacity 4 ==\n";
    {
        RingQueue<std::string> q(4);
        q.enqueue("A"); showQ("join A", q);
        q.enqueue("B"); showQ("join B", q);
        q.enqueue("C"); showQ("join C", q);
        std::string b1 = q.dequeue(); showQ("board", q, ("(boarded " + b1 + ")").c_str());
        q.enqueue("D"); showQ("join D", q);
        q.enqueue("E"); showQ("join E", q, "(tail wrapped to 1)");
        bool ok = q.enqueue("F"); showQ("join F", q, ok ? "" : "(F REFUSED - line full)");
        std::string b2 = q.dequeue(); showQ("board", q, ("(boarded " + b2 + ")").c_str());
    }

    std::cout << "\n== Test plan (d) ==\n";
    std::cout << "T1 pop from empty boot\n";
    {
        Boot b; bool thrown = false;
        try { b.pop(); } catch (const std::underflow_error& e) { thrown = true; std::cout << "  message: " << e.what() << "\n"; }
        CHECK(thrown, "pop on an empty boot throws std::underflow_error");
        thrown = false;
        try { b.top(); } catch (const std::underflow_error&) { thrown = true; }
        CHECK(thrown && b.empty() && b.size() == 0, "top on an empty boot throws; boot unchanged");
    }
    std::cout << "T2 LIFO order of the boot\n";
    {
        Boot b; for (int i = 1; i <= 4; ++i) b.push("P" + std::to_string(i));
        CHECK(b.top() == "P4" && b.size() == 4, "top is the parcel loaded last, size 4");
        bool lifo = b.pop() == "P4" && b.pop() == "P3" && b.top() == "P2" && b.size() == 2;
        CHECK(lifo, "P4 then P3 are unloaded first; P2 is now on top");
    }
    std::cout << "T3 joining a full line\n";
    {
        RingQueue<int> q(4);
        for (int i = 1; i <= 4; ++i) q.enqueue(i);
        CHECK(q.full(), "4 passengers fill a 4-seat line");
        CHECK(!q.enqueue(5), "5th passenger refused (enqueue returns false)");
        auto v = q.toVector();
        CHECK(q.size() == 4 && v == std::vector<int>({1, 2, 3, 4}), "refused join leaves the line unchanged");
    }
    std::cout << "T4 wrap-around in the circular buffer\n";
    {
        RingQueue<int> q(4);
        for (int i = 1; i <= 4; ++i) q.enqueue(i);
        q.dequeue(); q.dequeue();                 // head = 2
        q.enqueue(5); q.enqueue(6);               // tail wraps 0 -> 1 -> 2
        CHECK(q.tail() == 2 && q.head() == 2 && q.full(), "head=2, tail=2 after wrapping, line full");
        CHECK(q.toVector() == std::vector<int>({3, 4, 5, 6}), "order front->back is 3,4,5,6 across the wrap");
        CHECK(q.dequeue() == 3 && q.dequeue() == 4 && q.dequeue() == 5 && q.dequeue() == 6 && q.empty(),
              "dequeues come out in FIFO order and the line empties");
    }
    std::cout << "T5 dequeue from an empty line\n";
    {
        RingQueue<int> q(2); bool thrown = false;
        try { q.dequeue(); } catch (const std::underflow_error&) { thrown = true; }
        CHECK(thrown && q.empty(), "dequeue on an empty line throws");
    }
    std::cout << "T6 capacity 1 and invalid capacity\n";
    {
        RingQueue<int> q(1);
        CHECK(q.enqueue(7) && !q.enqueue(8) && q.dequeue() == 7 && q.empty(), "capacity-1 queue works");
        bool thrown = false;
        try { RingQueue<int> bad(0); } catch (const std::invalid_argument&) { thrown = true; }
        CHECK(thrown, "capacity 0 is rejected");
    }
    std::cout << "T7 many wrap-arounds (1000 join/board cycles)\n";
    {
        RingQueue<int> q(4); bool ok = true;
        for (int i = 0; i < 1000; ++i) { q.enqueue(i); if (q.dequeue() != i) ok = false; }
        CHECK(ok && q.empty(), "FIFO order survives 1000 wrap-arounds");
    }
    std::cout << "T8 stack frees all memory (evidence)\n";
    {
        const std::size_t before = Boot::liveNodes;
        {
            Boot b;
            for (int i = 0; i < 1000; ++i) b.push("parcel" + std::to_string(i));
            std::cout << "  nodes allocated while 1000 parcels are loaded: " << Boot::liveNodes - before << "\n";
            for (int i = 0; i < 400; ++i) b.pop();
            std::cout << "  nodes still allocated after 400 pops:           " << Boot::liveNodes - before << "\n";
            CHECK(Boot::liveNodes - before == 600, "node count equals the 600 parcels still loaded");
        }   // destructor runs here with 600 parcels still inside
        CHECK(Boot::liveNodes == before, "after destruction live nodes returned to " + std::to_string(before) + " (none leaked)");
        { Boot e; }
        CHECK(Boot::liveNodes == before, "destroying an empty stack is safe");
    }

    std::cout << (failures ? "\nSOME TESTS FAILED\n" : "\nALL TESTS PASSED\n");
    return failures ? 1 : 0;
}
