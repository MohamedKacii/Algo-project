// main.cpp
// Runs the two DFS versions on the benchmark and writes the measures in a csv file.
//
// usage :
//   dfs_knapsack run  <datasetDir> <n> <perFamily> <reps> <timeoutSec> <out.csv> [start] [count]
//   dfs_knapsack show <datasetDir> <n> <instanceId>
//
// run  : takes the first <perFamily> instances of each family (0 = all of them),
//        runs each algorithm <reps> times and keeps the average time.
//        [start] [count] let us run only a part of the list (to split long runs).
// show : solves one instance and prints the chosen items (for the presentation).

#include "knapsack.h"
#include "dfs.h"
#include <cstdio>
#include <cstdlib>
#include <string>
#include <algorithm>

using namespace std;

typedef Result (*Algo)(const Instance&, double);

string itemsToString(const vector<int>& v) {
    string s;
    for (size_t k = 0; k < v.size(); k++) {
        if (k > 0) s += " ";
        s += to_string(v[k]);
    }
    return s;
}

// runs one algorithm reps times on one instance and writes one csv line
void measure(FILE* out, const Instance& ins, const string& name, Algo algo, int reps, double timeoutSec) {
    double total = 0, mn = 1e18, mx = 0;
    Result r;
    int done = 0;
    for (int k = 0; k < reps; k++) {
        Clock::time_point t0 = Clock::now();
        r = algo(ins, timeoutSec);
        Clock::time_point t1 = Clock::now();
        double ms = chrono::duration<double, milli>(t1 - t0).count();
        total += ms;
        mn = min(mn, ms);
        mx = max(mx, ms);
        done++;
        if (r.timeout) break; // no need to repeat a run that already hit the limit
    }
    string status = r.timeout ? "TIMEOUT" : "OK";
    // on a timeout the time is just the limit, we keep it empty in the csv
    if (r.timeout) {
        fprintf(out, "%s,%s,%d,%lld,%s,%s,,,,,,,,%d,%lld,%d,%lld\n",
                ins.id.c_str(), ins.family.c_str(), ins.n, ins.capacity, name.c_str(),
                status.c_str(), done, r.nodes, r.maxDepth, r.memBytes);
    } else {
        fprintf(out, "%s,%s,%d,%lld,%s,%s,%lld,%lld,%d,%s,%.4f,%.4f,%.4f,%d,%lld,%d,%lld\n",
                ins.id.c_str(), ins.family.c_str(), ins.n, ins.capacity, name.c_str(),
                status.c_str(), r.value, r.weight, (int)r.chosen.size(),
                itemsToString(r.chosen).c_str(), total / done, mn, mx, done,
                r.nodes, r.maxDepth, r.memBytes);
    }
    fflush(out);
}

int main(int argc, char** argv) {
    if (argc < 2) {
        printf("usage: %s run|show ...\n", argv[0]);
        return 1;
    }
    string mode = argv[1];

    if (mode == "show") {
        if (argc < 5) { printf("usage: show <datasetDir> <n> <instanceId>\n"); return 1; }
        vector<Instance> all = loadInstances(argv[2], atoi(argv[3]));
        for (const Instance& ins : all) {
            if (ins.id != argv[4]) continue;
            printf("instance %s (%s)  n = %d  W = %lld\n", ins.id.c_str(), ins.family.c_str(), ins.n, ins.capacity);
            Result a = dfsRecursive(ins, 600);
            Result b = dfsIterative(ins, 600);
            printf("recursive DFS : value = %lld  weight = %lld  nodes = %lld\n", a.value, a.weight, a.nodes);
            printf("   items : %s\n", itemsToString(a.chosen).c_str());
            printf("iterative DFS : value = %lld  weight = %lld  nodes = %lld\n", b.value, b.weight, b.nodes);
            printf("   items : %s\n", itemsToString(b.chosen).c_str());
            return 0;
        }
        printf("instance %s not found\n", argv[4]);
        return 1;
    }

    if (mode == "run") {
        if (argc < 8) { printf("usage: run <datasetDir> <n> <perFamily> <reps> <timeoutSec> <out.csv> [start] [count]\n"); return 1; }
        string dir = argv[2];
        int n = atoi(argv[3]);
        int perFamily = atoi(argv[4]);
        int reps = atoi(argv[5]);
        double timeoutSec = atof(argv[6]);
        string outName = argv[7];
        vector<Instance> list = sampleByFamily(loadInstances(dir, n), perFamily);
        int start = argc > 8 ? atoi(argv[8]) : 0;
        int count = argc > 9 ? atoi(argv[9]) : (int)list.size();
        int end = min((int)list.size(), start + count);

        // header only if the file is new
        FILE* test = fopen(outName.c_str(), "r");
        bool isNew = (test == NULL);
        if (test) fclose(test);
        FILE* out = fopen(outName.c_str(), "a");
        if (isNew)
            fprintf(out, "instance_id,family,n,capacity,algorithm,status,value,weight,nb_items,items,avg_ms,min_ms,max_ms,reps,nodes,max_depth,mem_bytes\n");

        for (int k = start; k < end; k++) {
            // we change the order each time so one algorithm is not always run first
            if (k % 2 == 0) {
                measure(out, list[k], "DFS_recursive", dfsRecursive, reps, timeoutSec);
                measure(out, list[k], "DFS_iterative", dfsIterative, reps, timeoutSec);
            } else {
                measure(out, list[k], "DFS_iterative", dfsIterative, reps, timeoutSec);
                measure(out, list[k], "DFS_recursive", dfsRecursive, reps, timeoutSec);
            }
        }
        fclose(out);
        printf("done %d instances (n = %d)\n", end - start, n);
        return 0;
    }

    printf("unknown mode %s\n", mode.c_str());
    return 1;
}
