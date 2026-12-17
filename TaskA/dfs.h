//dfs.h
// Part A : exhaustive search with DFS for the 0/1 knapsack
// for every item we have 2 choices : dont take it, or take it (only if it fits)
// we dont cut branches with a bound, so its NOT branch and bound

#ifndef DFS_H
#define DFS_H

#include "knapsack.h"
#include <chrono>
using namespace std;

typedef chrono::steady_clock Clock;


// ---------- recursive version ----------

// global variables so we dont pass too many things to the function
const Instance* curIns;
long long bestVal;
long long bestW;
vector<int> currentItems;
vector<int> bestItems;

long long nbNodes;
bool timeIsUp;
Clock::time_point stopTime;

char* stackStart;       //to mesure the memory of the recursion
long long maxStack;
int deepest;


void recExplore(int i, long long weight, long long value)
{
    // the adress of a local variable tells us how deep the stack is
    char here;
    long long used = stackStart - &here;
    if (used > maxStack) maxStack = used;

    if (i > deepest)
        deepest = i;

    nbNodes++;

    //looking at the clock every time is slow so only every 1000000 nodes
    if (nbNodes % 1000000 == 0) {
        if (Clock::now() > stopTime) timeIsUp = true;
    }
    if (timeIsUp) return;


    if (i == curIns->items.size()) {   // end of the tree (leaf)
        if (value > bestVal) {
            bestVal = value;
            bestW = weight;
            bestItems = currentItems;
        }
        return;
    }

    const Item& it = curIns->items[i];

    // 1) dont take the item
    recExplore(i+1, weight, value);

    // 2) take it if there is place
    if (weight + it.weight <= curIns->capacity) {
        currentItems.push_back(it.index);
        recExplore(i + 1, weight + it.weight, value + it.profit);
        currentItems.pop_back();     //remove it again (backtrack)
    }
}


inline Result dfsRecursive(const Instance& ins, double timeoutSec)
{
    //reset everything
    curIns = &ins;
    bestVal = -1;
    bestW = 0;
    currentItems.clear();
    bestItems.clear();
    nbNodes = 0;
    timeIsUp = false;
    stopTime = Clock::now() + chrono::milliseconds((long long)(timeoutSec * 1000));
    maxStack = 0;
    deepest = 0;

    char start;
    stackStart = &start;

    recExplore(0, 0, 0);

    Result r;
    r.value = bestVal;
    r.weight = bestW;
    r.chosen = bestItems;
    r.timeout = timeIsUp;
    r.nodes = nbNodes;
    r.memBytes = maxStack;
    r.maxDepth = deepest;
    return r;
}


// ---------- iterative version , we make our own stack ----------

struct State {
    int i;
    long long weight;
    long long value;
    unsigned long long taken;   // bit number k = 1 means we took item k
};

inline Result dfsIterative(const Instance& ins, double timeoutSec)
{
    Result r;
    int n = ins.items.size();

    if (n > 64) {     // only 64 bits in taken
        r.timeout = true;
        return r;
    }

    Clock::time_point limit = Clock::now() + chrono::milliseconds((long long)(timeoutSec*1000));

    long long best = -1;
    long long bestWeight = 0;
    unsigned long long bestTaken = 0;

    long long nodes = 0;
    int maxSize = 0;

    vector<State> st;
    st.push_back( {0, 0, 0, 0} );   //start of the tree

    while (!st.empty())
    {
        if (st.size() > maxSize)
            maxSize = st.size();

        State s = st.back();
        st.pop_back();
        nodes++;

        if (nodes % 1000000 == 0) {
            if (Clock::now() > limit) {
                r.timeout = true;
                break;
            }
        }

        if (s.i == n) {   //leaf
            if (s.value > best) {
                best = s.value;
                bestWeight = s.weight;
                bestTaken = s.taken;
            }
            continue;
        }

        const Item& it = ins.items[s.i];

        // we push "take" first, so "dont take" comes out first (same order as recursive)
        if (s.weight + it.weight <= ins.capacity) {
            unsigned long long t = s.taken | (1ULL << s.i);
            st.push_back({s.i+1, s.weight + it.weight, s.value + it.profit, t});
        }
        st.push_back({ s.i+1, s.weight, s.value, s.taken });
    }

    r.value = best;
    r.weight = bestWeight;

    //get the items back from the bits
    for (int k = 0; k < n; k++) {
        if (bestTaken & (1ULL << k))
            r.chosen.push_back(ins.items[k].index);
    }

    r.nodes = nodes;
    r.maxDepth = maxSize;
    r.memBytes = maxSize * sizeof(State);
    return r;
}

#endif
