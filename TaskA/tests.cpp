// tests.cpp
// Tests for the two DFS versions. Each test prints PASS or FAIL.
// The descriptions of the tests are in TESTS.md.
//
// usage : tests <datasetDir>
//
// To check the optimal values on the dataset we use a small bottom-up DP (dpCheck).
// It is only a checking tool for the tests, the real DP part of the project is done by member C.

#include "knapsack.h"
#include "dfs.h"
#include <cstdio>
#include <algorithm>
#include <set>

using namespace std;

int passed = 0, failed = 0;

void check(bool ok, const string& name) {
    if (ok) { passed++; printf("PASS  %s\n", name.c_str()); }
    else    { failed++; printf("FAIL  %s\n", name.c_str()); }
}

// builds an instance by hand : weights and profits, items numbered 1..n
Instance makeInstance(long long W, vector<long long> w, vector<long long> p) {
    Instance ins;
    ins.id = "hand";
    ins.family = "hand";
    ins.n = w.size();
    ins.replicate = 1;
    ins.capacity = W;
    for (size_t k = 0; k < w.size(); k++) ins.items.push_back({(int)k + 1, w[k], p[k]});
    return ins;
}

// simple bottom-up DP, only gives the optimal value
long long dpCheck(const Instance& ins) {
    vector<long long> best(ins.capacity + 1, 0);
    for (const Item& it : ins.items)
        for (long long c = ins.capacity; c >= it.weight; c--)
            best[c] = max(best[c], best[c - it.weight] + it.profit);
    return best[ins.capacity];
}

// the chosen items must really give the value and fit in the knapsack
bool solutionIsValid(const Instance& ins, const Result& r) {
    long long w = 0, p = 0;
    set<int> seen;
    for (int idx : r.chosen) {
        if (seen.count(idx)) return false; // same item twice
        seen.insert(idx);
        bool found = false;
        for (const Item& it : ins.items)
            if (it.index == idx) { w += it.weight; p += it.profit; found = true; }
        if (!found) return false;
    }
    return w <= ins.capacity && p == r.value && w == r.weight;
}

// runs both versions on a hand instance and compares with what we expect
void handTest(const string& name, const Instance& ins, long long expValue, vector<int> expItems) {
    Result a = dfsRecursive(ins, 60);
    Result b = dfsIterative(ins, 60);
    check(a.value == expValue && a.chosen == expItems && solutionIsValid(ins, a), name + " (recursive)");
    check(b.value == expValue && b.chosen == expItems && solutionIsValid(ins, b), name + " (iterative)");
}

// all instances of size n (or the first perFamily of each family)
void datasetTest(const string& dir, int n, int perFamily, double timeoutSec) {
    vector<Instance> list = sampleByFamily(loadInstances(dir, n), perFamily);
    int okValue = 0, okValid = 0, okSame = 0, total = list.size();
    for (const Instance& ins : list) {
        Result a = dfsRecursive(ins, timeoutSec);
        Result b = dfsIterative(ins, timeoutSec);
        long long opt = dpCheck(ins);
        if (!a.timeout && !b.timeout && a.value == opt && b.value == opt) okValue++;
        if (solutionIsValid(ins, a) && solutionIsValid(ins, b)) okValid++;
        if (a.chosen == b.chosen) okSame++;
    }
    string tag = "n=" + to_string(n) + ", " + to_string(total) + " instances";
    printf("      (%s : optimal %d, valid %d, same items %d)\n", tag.c_str(), okValue, okValid, okSame);
    check(total > 0 && okValue == total, "T12 dataset " + tag + " : value = DP optimum");
    check(total > 0 && okValid == total, "T13 dataset " + tag + " : chosen items are valid");
    check(total > 0 && okSame == total, "T14 dataset " + tag + " : recursive and iterative pick the same items");
}

int main(int argc, char** argv) {
    string dir = argc > 1 ? argv[1] : "..";

    printf("--- small hand made instances ---\n");
    // T1 textbook example
    handTest("T1 classic example W=50", makeInstance(50, {10, 20, 30}, {60, 100, 120}), 220, {2, 3});
    // T2 empty knapsack
    handTest("T2 capacity 0", makeInstance(0, {5, 3}, {10, 4}), 0, {});
    // T3 nothing fits
    handTest("T3 every item too heavy", makeInstance(4, {5, 6, 7}, {10, 20, 30}), 0, {});
    // T4 everything fits
    handTest("T4 all items fit", makeInstance(100, {10, 20, 30}, {1, 2, 3}), 6, {1, 2, 3});
    // T5 an item with weight exactly W
    handTest("T5 item weight equal to W", makeInstance(10, {10, 3}, {50, 20}), 50, {1});
    // T6 the best ratio item is not in the optimal solution
    handTest("T6 greedy trap", makeInstance(10, {6, 5, 5}, {30, 20, 20}), 40, {2, 3});
    // T7 a single item
    handTest("T7 one item", makeInstance(7, {7}, {9}), 9, {1});

    // T8 two optimal solutions : both versions must give the same value and the same set
    {
        Instance ins = makeInstance(5, {5, 5}, {8, 8});
        Result a = dfsRecursive(ins, 60), b = dfsIterative(ins, 60);
        check(a.value == 8 && b.value == 8 && a.chosen == b.chosen, "T8 two optimal solutions, same answer");
    }

    // T9 the timeout stops the search : 40 items that all fit = 2^41 nodes
    {
        vector<long long> w(40, 1), p(40, 1);
        Instance ins = makeInstance(1000, w, p);
        Result a = dfsRecursive(ins, 0.05), b = dfsIterative(ins, 0.05);
        check(a.timeout && b.timeout, "T9 timeout is detected on n=40");
    }

    // T10 if everything fits nothing is cut : the tree has 2^(n+1)-1 nodes
    {
        vector<long long> w(10, 1), p(10, 1);
        Instance ins = makeInstance(1000, w, p);
        Result a = dfsRecursive(ins, 60), b = dfsIterative(ins, 60);
        check(a.nodes == 2047 && b.nodes == 2047, "T10 full tree n=10 has 2047 nodes");
    }

    // T11 memory of DFS grows with n, not with 2^n
    {
        vector<long long> w(20, 1), p(20, 1);
        Instance ins = makeInstance(1000, w, p);
        Result a = dfsRecursive(ins, 60), b = dfsIterative(ins, 60);
        check(a.maxDepth == 20 && b.maxDepth <= 21, "T11 depth 20 and stack size <= n+1");
    }

    printf("--- benchmark instances (checked with a DP) ---\n");
    datasetTest(dir, 10, 0, 60);  // all 1000 instances
    datasetTest(dir, 20, 0, 60);  // all 1000 instances
    datasetTest(dir, 30, 1, 300); // first instance of each family

    printf("\n%d passed, %d failed\n", passed, failed);
    return failed == 0 ? 0 : 1;
}
