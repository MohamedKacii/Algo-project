// tests_bfs.cpp
// Tests for iterative BFS on 0/1 Knapsack.

#include "knapsack.h"
#include "bfs.h"
#include <cstdio>
#include <algorithm>
#include <set>

using namespace std;

int passed = 0, failed = 0;

void check(bool ok, const string& name) {
    if (ok) { passed++; printf("PASS  %s\n", name.c_str()); }
    else    { failed++; printf("FAIL  %s\n", name.c_str()); }
}

Instance makeInstance(long long W, vector<long long> w, vector<long long> p) {
    Instance ins;
    ins.id = "hand";
    ins.family = "hand";
    ins.n = (int)w.size();
    ins.replicate = 1;
    ins.capacity = W;
    for (size_t k = 0; k < w.size(); k++) ins.items.push_back({(int)k + 1, w[k], p[k]});
    return ins;
}

long long dpCheck(const Instance& ins) {
    vector<long long> best(ins.capacity + 1, 0);
    for (const Item& it : ins.items)
        for (long long c = ins.capacity; c >= it.weight; c--)
            best[c] = max(best[c], best[c - it.weight] + it.profit);
    return best[ins.capacity];
}

bool solutionIsValid(const Instance& ins, const Result& r) {
    long long w = 0, p = 0;
    set<int> seen;
    for (int idx : r.chosen) {
        if (seen.count(idx)) return false;
        seen.insert(idx);
        bool found = false;
        for (const Item& it : ins.items)
            if (it.index == idx) { w += it.weight; p += it.profit; found = true; }
        if (!found) return false;
    }
    return w <= ins.capacity && p == r.value && w == r.weight;
}

void handTest(const string& name, const Instance& ins, long long expValue, vector<int> expItems) {
    Result r = bfsIterative(ins, 60);
    check(r.value == expValue && r.chosen == expItems && solutionIsValid(ins, r), name + " (bfs)");
}

int main() {
    printf("--- small hand made instances (BFS) ---\n");
    handTest("T1 classic example W=50", makeInstance(50, {10, 20, 30}, {60, 100, 120}), 220, {2, 3});
    handTest("T2 capacity 0", makeInstance(0, {5, 3}, {10, 4}), 0, {});
    handTest("T3 every item too heavy", makeInstance(4, {5, 6, 7}, {10, 20, 30}), 0, {});
    handTest("T4 all items fit", makeInstance(100, {10, 20, 30}, {1, 2, 3}), 6, {1, 2, 3});
    handTest("T5 item weight equal to W", makeInstance(10, {10, 3}, {50, 20}), 50, {1});
    handTest("T6 greedy trap", makeInstance(10, {6, 5, 5}, {30, 20, 20}), 40, {2, 3});
    handTest("T7 one item", makeInstance(7, {7}, {9}), 9, {1});

    {
        vector<long long> w(30, 1), p(30, 1);
        Instance ins = makeInstance(1000, w, p);
        Result r = bfsIterative(ins, 0.02);
        check(r.timeout, "T8 timeout is detected on large tree");
    }

    printf("\n%d passed, %d failed\n", passed, failed);
    return failed == 0 ? 0 : 1;
}