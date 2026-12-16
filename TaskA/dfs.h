// dfs.h
// Part A : exhaustive search for the 0/1 knapsack with Depth First Search.
//   - dfsRecursive : explores the decision tree with recursive calls
//   - dfsIterative : same exploration but with our own stack
// At level i of the tree we decide for item i : exclude it or include it.
// We only include an item if it still fits in the knapsack (feasibility check).
// No upper bound pruning, so it stays an exhaustive search (not branch and bound).

#ifndef DFS_H
#define DFS_H

#include "knapsack.h"
#include <chrono>
#include <vector>

using namespace std;

typedef chrono::steady_clock Clock;

const long long CHECK_EVERY = (1LL << 20) - 1;

// ---------------------------------------------------------------
// Recursive DFS
// ---------------------------------------------------------------

static const Instance* R_ins;
static long long R_bestValue;
static long long R_bestWeight;
static vector<int> R_current;
static vector<int> R_bestSet;
static long long R_nodes;
static bool R_timeout;
static Clock::time_point R_deadline;
static char* R_stackBase;
static long long R_maxStackBytes;
static int R_maxDepth;

static void recExplore(int i, long long weight, long long value) {
    char marker;
    long long used = (long long)(R_stackBase - &marker);
    if (used > R_maxStackBytes) R_maxStackBytes = used;
    if (i > R_maxDepth) R_maxDepth = i;

    R_nodes++;
    if ((R_nodes & CHECK_EVERY) == 0 && Clock::now() > R_deadline) R_timeout = true;
    if (R_timeout) return;

    int n = R_ins->items.size();
    if (i == n) { // leaf = one complete solution
        if (value > R_bestValue) {
            R_bestValue = value;
            R_bestWeight = weight;
            R_bestSet = R_current;
        }
        return;
    }

    const Item& it = R_ins->items[i];

    recExplore(i + 1, weight, value);

    if (weight + it.weight <= R_ins->capacity) {
        R_current.push_back(it.index);
        recExplore(i + 1, weight + it.weight, value + it.profit);
        R_current.pop_back();
    }
}

inline Result dfsRecursive(const Instance& ins, double timeoutSec) {
    R_ins = &ins;
    R_bestValue = -1;
    R_bestWeight = 0;
    R_current.clear();
    R_bestSet.clear();
    R_nodes = 0;
    R_timeout = false;
    R_deadline = Clock::now() + chrono::microseconds((long long)(timeoutSec * 1e6));
    R_maxStackBytes = 0;
    R_maxDepth = 0;
    char base;
    R_stackBase = &base;

    recExplore(0, 0, 0);

    Result r;
    r.value = R_bestValue;
    r.weight = R_bestWeight;
    r.chosen = R_bestSet;
    r.timeout = R_timeout;
    r.nodes = R_nodes;
    r.memBytes = R_maxStackBytes;
    r.maxDepth = R_maxDepth;
    return r;
}

// ---------------------------------------------------------------
// Iterative DFS
// ---------------------------------------------------------------

struct State {
    int i;
    long long weight;
    long long value;
    unsigned long long taken;
};

inline Result dfsIterative(const Instance& ins, double timeoutSec) {
    Result r;
    int n = ins.items.size();
    if (n > 64) {
        r.timeout = true;
        return r;
    }
    Clock::time_point deadline = Clock::now() + chrono::microseconds((long long)(timeoutSec * 1e6));

    long long bestValue = -1, bestWeight = 0;
    unsigned long long bestTaken = 0;
    long long nodes = 0;
    size_t maxSize = 0;

    vector<State> stack;
    stack.push_back({0, 0, 0, 0ULL});

    while (!stack.empty()) {
        if (stack.size() > maxSize) maxSize = stack.size();
        State s = stack.back();
        stack.pop_back();

        nodes++;
        if ((nodes & CHECK_EVERY) == 0 && Clock::now() > deadline) {
            r.timeout = true;
            break;
        }

        if (s.i == n) { // leaf
            if (s.value > bestValue) {
                bestValue = s.value;
                bestWeight = s.weight;
                bestTaken = s.taken;
            }
            continue;
        }

        const Item& it = ins.items[s.i];
        // "take" is pushed first so "skip" is popped first, same order as the recursive version
        if (s.weight + it.weight <= ins.capacity) {
            stack.push_back({s.i + 1, s.weight + it.weight, s.value + it.profit,
                             s.taken | (1ULL << s.i)});
        }
        stack.push_back({s.i + 1, s.weight, s.value, s.taken});
    }

    r.value = bestValue;
    r.weight = bestWeight;
    for (int k = 0; k < n; k++)
        if (bestTaken & (1ULL << k)) r.chosen.push_back(ins.items[k].index);
    r.nodes = nodes;
    r.maxDepth = (int)maxSize;
    r.memBytes = (long long)(maxSize * sizeof(State));
    return r;
}

#endif
