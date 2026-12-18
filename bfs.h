// bfs.h
// Part 1, Task 1.B: exhaustive search for the 0/1 knapsack with Breadth-First Search.
// Explores the decision tree level by level using a FIFO queue.
// At level i of the tree we decide for item i: exclude it or include it.
// Feasibility check only (no upper-bound pruning), keeping it an exhaustive search.

#ifndef BFS_H
#define BFS_H

#include "knapsack.h"
#include <chrono>
#include <queue>
#include <vector>
#include <algorithm>

using namespace std;

typedef chrono::steady_clock Clock;

const long long BFS_CHECK_EVERY = (1LL << 14) - 1;

struct BfsNode {
    int i;
    long long weight;
    long long value;
    int parent;
    int itemIdx;
    bool included;
};

inline vector<int> reconstructBfsChosen(const vector<BfsNode>& nodes, int leafId) {
    vector<int> chosen;
    int cur = leafId;
    while (cur >= 0) {
        if (nodes[cur].included) {
            chosen.push_back(nodes[cur].itemIdx);
        }
        cur = nodes[cur].parent;
    }
    reverse(chosen.begin(), chosen.end());
    return chosen;
}

inline Result bfsIterative(const Instance& ins, double timeoutSec, size_t maxQueueStates = 5000000) {
    Result r;
    int n = (int)ins.items.size();
    Clock::time_point deadline = Clock::now() + chrono::microseconds((long long)(timeoutSec * 1e6));

    long long bestValue = 0, bestWeight = 0;
    int bestLeafId = -1;
    long long nodes = 0;
    size_t maxQueueSize = 0;

    if (n == 0 || ins.capacity <= 0) {
        r.value = 0;
        r.weight = 0;
        r.timeout = false;
        r.nodes = 0;
        r.maxDepth = 0;
        r.memBytes = 0;
        return r;
    }

    vector<BfsNode> nodesPool;
    nodesPool.push_back({0, 0, 0, -1, -1, false});

    queue<int> q;
    q.push(0);
    maxQueueSize = q.size();

    while (!q.empty()) {
        if (q.size() > maxQueueSize) maxQueueSize = q.size();
        if (q.size() > maxQueueStates) {
            r.timeout = true;
            break;
        }

        int nodeId = q.front();
        q.pop();

        nodes++;
        if ((nodes & BFS_CHECK_EVERY) == 0 && Clock::now() > deadline) {
            r.timeout = true;
            break;
        }

        int i = nodesPool[nodeId].i;
        long long w = nodesPool[nodeId].weight;
        long long v = nodesPool[nodeId].value;

        if (i > r.maxDepth) r.maxDepth = i;

        if (i == n) { // leaf = one complete solution
            if (v > bestValue) {
                bestValue = v;
                bestWeight = w;
                bestLeafId = nodeId;
            }
            continue;
        }

        const Item& it = ins.items[i];

        // Exclude item i
        int exclId = (int)nodesPool.size();
        nodesPool.push_back({i + 1, w, v, nodeId, it.index, false});
        q.push(exclId);

        // Include item i if capacity allows
        if (w + it.weight <= ins.capacity) {
            int inclId = (int)nodesPool.size();
            nodesPool.push_back({i + 1, w + it.weight, v + it.profit, nodeId, it.index, true});
            q.push(inclId);
        }
    }

    r.value = bestValue;
    r.weight = bestWeight;
    if (bestLeafId >= 0) r.chosen = reconstructBfsChosen(nodesPool, bestLeafId);
    r.nodes = nodes;
    r.memBytes = (long long)(maxQueueSize * sizeof(int) + nodesPool.size() * sizeof(BfsNode));
    return r;
}

#endif