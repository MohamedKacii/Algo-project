// tests.cpp
//tests for the 2 dfs, every test prints PASS or FAIL
//
// usage : tests <datasetDir>
//
// dpCheck is a small DP only to verify our answers
// (the real DP of the project is done by member C)

#include "knapsack.h"
#include "dfs.h"
#include <cstdio>
using namespace std;


int passed = 0;
int failed = 0;

void check(bool ok, string name)
{
    if (ok) {
        passed++;
        printf("PASS  %s\n", name.c_str());
    } else {
        failed++;
        printf("FAIL  %s\n", name.c_str());
    }
}


// make a small instance by hand, items are numbered from 1
Instance makeInstance(long long W, vector<long long> w, vector<long long> p) {
    Instance ins;
    ins.id = "hand";
    ins.family = "hand";
    ins.n = w.size();
    ins.replicate = 1;
    ins.capacity = W;

    for (int i = 0; i < w.size(); i++) {
        ins.items.push_back({i+1, w[i], p[i]});
    }
    return ins;
}


//bottom up DP , gives only the best value
long long dpCheck(Instance ins)
{
    vector<long long> best(ins.capacity + 1, 0);

    for (int i = 0; i < ins.items.size(); i++) {
        long long w = ins.items[i].weight;
        long long p = ins.items[i].profit;

        for (long long c = ins.capacity; c >= w; c--) {
            if (best[c - w] + p > best[c])
                best[c] = best[c - w] + p;
        }
    }
    return best[ins.capacity];
}


// check the chosen items realy give this value and fit in the bag
bool solutionIsValid(Instance ins, Result r)
{
    long long w = 0, p = 0;

    for (int i = 0; i < r.chosen.size(); i++)
    {
        //same item 2 times is not allowed
        for (int j = i+1; j < r.chosen.size(); j++) {
            if (r.chosen[i] == r.chosen[j]) return false;
        }

        bool found = false;
        for (int k = 0; k < ins.items.size(); k++) {
            if (ins.items[k].index == r.chosen[i]) {
                w += ins.items[k].weight;
                p += ins.items[k].profit;
                found = true;
            }
        }
        if (found == false) return false;
    }

    return w <= ins.capacity && p == r.value && w == r.weight;
}


void handTest(string name, Instance ins, long long expValue, vector<int> expItems)
{
    Result a = dfsRecursive(ins, 60);
    Result b = dfsIterative(ins, 60);

    check(a.value == expValue && a.chosen == expItems && solutionIsValid(ins, a), name + " (recursive)");
    check(b.value == expValue && b.chosen == expItems && solutionIsValid(ins, b), name + " (Iterative)");
}


// test on the instances of the dataset
void datasetTest(string dir, int n, int perFamily, double timeoutSec)
{
    vector<Instance> list = sampleByFamily(loadInstances(dir, n), perFamily);

    int total = list.size();
    int okValue = 0;
    int okValid = 0;
    int okSame = 0;

    for (int i = 0; i < list.size(); i++) {
        Instance ins = list[i];
        Result a = dfsRecursive(ins, timeoutSec);
        Result b = dfsIterative(ins, timeoutSec);
        long long opt = dpCheck(ins);

        if (!a.timeout && !b.timeout && a.value == opt && b.value == opt)
            okValue++;
        if (solutionIsValid(ins, a) && solutionIsValid(ins, b))
            okValid++;
        if (a.chosen == b.chosen)
            okSame++;
    }

    string tag = "n=" + to_string(n) + ", " + to_string(total) + " instances";

    printf("      (%s : optimal %d, valid %d, same items %d)\n", tag.c_str(), okValue, okValid, okSame);

    check(total > 0 && okValue == total, "T12 dataset " + tag + " : same value as the DP");
    check(total > 0 && okValid == total, "T13 Dataset " + tag + " : chosen items are valid");
    check(total > 0 && okSame == total, "T14 dataset " + tag + " : recursive and iterative take same items");
}


int main(int argc, char** argv)
{
    string dir = "..";
    if (argc > 1) dir = argv[1];

    printf("--- small instances made by hand ---\n");

    //T1 the example from the course
    handTest("T1 classic example W=50", makeInstance(50, {10,20,30}, {60,100,120}), 220, {2,3});

    // T2 bag with 0 capacity
    handTest("T2 capacity is 0", makeInstance(0, {5, 3}, {10, 4}), 0, {});

    //T3 nothing fits
    handTest("T3 all items too heavy", makeInstance(4, {5,6,7}, {10,20,30}), 0, {});

    // T4 everything fits
    handTest("T4 All items fit", makeInstance(100, {10, 20, 30}, {1, 2, 3}), 6, {1, 2, 3});

    //T5 weight exactly equal W
    handTest("T5 item weight equal to W", makeInstance(10, {10,3}, {50,20}), 50, {1});

    // T6 greedy by ratio would be wrong here
    handTest("T6 greedy trap", makeInstance(10, {6,5,5}, {30,20,20}), 40, {2,3});

    //T7
    handTest("T7 only one item", makeInstance(7, {7}, {9}), 9, {1});

    // T8 two solutions with the same value, both dfs must pick the same one
    Instance t8 = makeInstance(5, {5,5}, {8,8});
    Result a8 = dfsRecursive(t8, 60);
    Result b8 = dfsIterative(t8, 60);
    check(a8.value == 8 && b8.value == 8 && a8.chosen == b8.chosen, "T8 two best solutions, same answer");

    // T9 timeout : 40 items that all fit is way too many nodes
    vector<long long> ones40(40, 1);
    Instance t9 = makeInstance(1000, ones40, ones40);
    Result a9 = dfsRecursive(t9, 0.05);
    Result b9 = dfsIterative(t9, 0.05);
    check(a9.timeout && b9.timeout, "T9 timeout works on n=40");

    // T10 everything fits so the tree is full : 2^11 - 1 = 2047 nodes
    vector<long long> ones10(10, 1);
    Instance t10 = makeInstance(1000, ones10, ones10);
    Result a10 = dfsRecursive(t10, 60);
    Result b10 = dfsIterative(t10, 60);
    check(a10.nodes == 2047 && b10.nodes == 2047, "T10 full tree n=10 has 2047 nodes");

    //T11 memory grows like n and not like 2^n
    vector<long long> ones20(20, 1);
    Instance t11 = makeInstance(1000, ones20, ones20);
    Result a11 = dfsRecursive(t11, 60);
    Result b11 = dfsIterative(t11, 60);
    check(a11.maxDepth == 20 && b11.maxDepth <= 21, "T11 depth 20 and stack size <= n+1");


    printf("--- dataset instances (checked with a DP) ---\n");
    datasetTest(dir, 10, 0, 60);    // all of them
    datasetTest(dir, 20, 0, 60);
    datasetTest(dir, 30, 1, 300);   //first one of each family

    printf("\n%d passed, %d failed\n", passed, failed);

    if (failed == 0) return 0;
    return 1;
}
