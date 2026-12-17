// main.cpp//

#include "knapsack.h"
#include "dfs.h"
#include <cstdio>
#include <cstdlib>
using namespace std;


string itemsToString(vector<int> v)
{
    string s = "";
    for (int i = 0; i < v.size(); i++) {
        if (i > 0)
            s = s + " ";
        s = s + to_string(v[i]);
    }
    return s;
}


// run one algorithm on one instance (reps times) and write 1 line in the csv
void measure(FILE* out, Instance ins, bool recursive, int reps, double timeoutSec) {
    double total = 0;
    double mn = 0, mx = 0;
    int done = 0;
    Result r;

    for (int k = 0; k < reps; k++)
    {
        Clock::time_point t0 = Clock::now();

        if (recursive)
            r = dfsRecursive(ins, timeoutSec);
        else
            r = dfsIterative(ins, timeoutSec);

        Clock::time_point t1 = Clock::now();
        double ms = chrono::duration<double, milli>(t1 - t0).count();

        total = total + ms;
        if (k == 0 || ms < mn) mn = ms;
        if (ms > mx) mx = ms;
        done++;

        if (r.timeout) break;   //no point to do it again if it was too long
    }

    string name = "DFS_iterative";
    if (recursive) name = "DFS_recursive";

    fprintf(out, "%s,%s,%d,%lld,%s,", ins.id.c_str(), ins.family.c_str(), ins.n, ins.capacity, name.c_str());

    if (r.timeout) {
        // leave value and times empty
        fprintf(out, "TIMEOUT,,,,,,,,%d,%lld,%d,%lld\n", done, r.nodes, r.maxDepth, r.memBytes);
    }
    else {
        fprintf(out, "OK,%lld,%lld,%d,%s,", r.value, r.weight, (int)r.chosen.size(), itemsToString(r.chosen).c_str());
        fprintf(out, "%.4f,%.4f,%.4f,%d,%lld,%d,%lld\n", total/done, mn, mx, done, r.nodes, r.maxDepth, r.memBytes);
    }
    fflush(out);
}


int main(int argc, char** argv)
{
    if (argc < 2) {
        printf("Usage : %s run or show ...\n", argv[0]);
        return 1;
    }

    string mode = argv[1];

    if (mode == "show")
    {
        if (argc < 5) {
            printf("usage: show <datasetDir> <n> <instanceId>\n");
            return 1;
        }

        vector<Instance> all = loadInstances(argv[2], atoi(argv[3]));

        for (int i = 0; i < all.size(); i++) {
            if (all[i].id != argv[4]) continue;

            Instance ins = all[i];
            printf("Instance %s (%s)   n = %d   W = %lld\n", ins.id.c_str(), ins.family.c_str(), ins.n, ins.capacity);

            Result a = dfsRecursive(ins, 600);
            Result b = dfsIterative(ins, 600);

            printf("Recursive dfs : value = %lld , weight = %lld , nodes = %lld\n", a.value, a.weight, a.nodes);
            printf("  items taken : %s\n", itemsToString(a.chosen).c_str());
            printf("iterative DFS : value = %lld, weight = %lld, nodes = %lld\n", b.value, b.weight, b.nodes);
            printf("  Items taken : %s\n", itemsToString( b.chosen ).c_str());
            return 0;
        }

        printf("didnt find the instance %s\n", argv[4]);
        return 1;
    }


    if (mode == "run") {
        if (argc < 8) {
            printf("usage: run <datasetDir> <n> <perFamily> <reps> <timeoutSec> <out.csv> [start] [count]\n");
            return 1;
        }

        int n = atoi(argv[3]);
        int perFamily = atoi(argv[4]);
        int reps = atoi( argv[5] );
        double timeoutSec = atof(argv[6]);
        string outName = argv[7];

        vector<Instance> list = sampleByFamily(loadInstances(argv[2], n), perFamily);

        // start and count are optional, to cut a long run in pieces
        int start = 0;
        int howMany = list.size();
        if (argc > 8) start = atoi(argv[8]);
        if (argc > 9) howMany = atoi(argv[9]);

        int end = start + howMany;
        if (end > list.size())
            end = list.size();

        //we write the header only when the file doesnt exist yet
        FILE* check = fopen(outName.c_str(), "r");
        bool isNew = false;
        if (check == NULL)
            isNew = true;
        else
            fclose(check);

        FILE* out = fopen(outName.c_str(), "a");
        if (isNew) {
            fprintf(out, "instance_id,family,n,capacity,algorithm,status,value,weight,nb_items,items,avg_ms,min_ms,max_ms,reps,nodes,max_depth,mem_bytes\n");
        }

        for (int k = start; k < end; k++)
        {
            // change who goes first every time, to be fair
            if (k % 2 == 0) {
                measure(out, list[k], true, reps, timeoutSec);
                measure(out, list[k], false, reps, timeoutSec);
            } else {
                measure(out, list[k], false, reps, timeoutSec);
                measure(out, list[k], true, reps, timeoutSec);
            }
        }

        fclose(out);
        printf("Finished %d instances (n = %d)\n", end - start, n);
        return 0;
    }

    printf("unknow mode %s\n", mode.c_str());
    return 1;
}
