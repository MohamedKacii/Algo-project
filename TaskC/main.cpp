
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <cstring>
#include <chrono>
using namespace std;

//limits
const int MAX_N        = 10005;
const int MAX_INST     = 1005;
const int MAX_CELLS    = 20000000;
const int RUNS         = 3;

//basic data
struct Item
{
    int id;
    int weight;
    int profit;
};

struct Instance
{
    char id[20];
    int capacity;
};

Item items[MAX_N];
Instance instances[MAX_INST];
int numInstances = 0;

long long dp[MAX_CELLS];

int n_cur = 0;
int W_cur = 0;

//Top-Down DP (memoization)
long long solveTD(int i, int c)
{
    if (i == n_cur) return 0;

    long long& res = dp[i * (W_cur + 1) + c];
    if (res != -1) return res;

    res = solveTD(i + 1, c); //skip i

    if (items[i].weight <= c)     //take i
    {
        long long cand = items[i].profit + solveTD(i + 1, c - items[i].weight);
        if (cand > res) res = cand;
    }
    return res;
}

//Bottom-Up DP (tabulation, 2D)
long long solveBU()
{
    int stride = W_cur + 1;

    // row 0 = capacity 0..W with 0 items
    for (int c = 0; c <= W_cur; c++) dp[c] = 0;

    for (int i = 1; i <= n_cur; i++)
    {
        int w = items[i - 1].weight;
        int p = items[i - 1].profit;
        for (int c = 0; c <= W_cur; c++)
        {
            long long best = dp[(i - 1) * stride + c];   // skip
            if (w <= c)
            {
                long long cand = dp[(i - 1) * stride + (c - w)] + p; // take
                if (cand > best) best = cand;
            }
            dp[i * stride + c] = best;
        }
    }
    return dp[n_cur * stride + W_cur];
}

//reconstruct selected items
int reconstructTD(int W, int selectedIds[])
{
    int count = 0;
    int c = W;
    int stride = W_cur + 1;
    for (int i = 0; i < n_cur; i++)
    {
        if (items[i].weight <= c)
        {
            long long cur      = dp[i * stride + c];
            long long withItem = items[i].profit + dp[(i + 1) * stride + (c - items[i].weight)];
            if (cur == withItem)
            {
                selectedIds[count++] = items[i].id;
                c -= items[i].weight;
            }
        }
    }
    return count;
}

int reconstructBU(int W, int selectedIds[])
{
    int count = 0;
    int c = W;
    int stride = W_cur + 1;
    for (int i = n_cur; i > 0; i--)
    {
        if (dp[i * stride + c] != dp[(i - 1) * stride + c])
        {
            selectedIds[count++] = items[i - 1].id;
            c -= items[i - 1].weight;
        }
    }
    return count;
}

//capacity lookup
int findCapacity(const char* id)
{
    for (int i = 0; i < numInstances; i++)
    {
        if (strcmp(instances[i].id, id) == 0) return instances[i].capacity;
    }
    return -1;
}

//output file
ofstream out;

void processInstance(const char* id, int count)
{
    int W = findCapacity(id);
    if (W < 0 || W == 0)
    {
        out << id << "," << count << "," << W
            << ",SKIP,SKIP,SKIP,SKIP,NOT_FOUND\n";
        return;
    }

    n_cur = count;
    W_cur = W;

    long long cells = (long long)(n_cur + 1) * (W_cur + 1);
    if (cells > MAX_CELLS)
    {
        out << id << "," << n_cur << "," << W
            << ",SKIP,SKIP,SKIP,SKIP,TOO_LARGE\n";
        return;
    }

    //Top-Down: RUNS times
    double tdTotal = 0;
    long long tdVal = 0;
    for (int r = 0; r < RUNS; r++)
    {
        memset(dp, 0xFF, cells * sizeof(long long));

        for (int c = 0; c <= W_cur; c++)
        {
            dp[n_cur * (W_cur + 1) + c] = 0;
        }

        auto t0 = chrono::steady_clock::now();
        tdVal = solveTD(0, W);
        auto t1 = chrono::steady_clock::now();
        tdTotal += chrono::duration<double, milli>(t1 - t0).count();
    }
    double tdMs = tdTotal / RUNS;

    int tdSelected[MAX_N];
    int tdCount = reconstructTD(W, tdSelected);

    //Bottom-Up: RUNS times
    double buTotal = 0;
    long long buVal = 0;
    for (int r = 0; r < RUNS; r++)
    {
        auto t0 = chrono::steady_clock::now();
        buVal = solveBU();
        auto t1 = chrono::steady_clock::now();
        buTotal += chrono::duration<double, milli>(t1 - t0).count();
    }
    double buMs = buTotal / RUNS;

    int buSelected[MAX_N];
    int buCount = reconstructBU(W, buSelected);

    out << id << "," << n_cur << "," << W << ","
        << tdMs << "," << buMs << ","
        << tdVal << "," << buVal << ","
        << (tdVal == buVal ? "OK" : "MISMATCH") << "\n";
}

//main
int main()
{
    const char* folders[] =
    {
        "knapsack_n0010", "knapsack_n0020", "knapsack_n0030", "knapsack_n0050",
        "knapsack_n0075", "knapsack_n0100", "knapsack_n0150", "knapsack_n0250",
        "knapsack_n0400", "knapsack_n0650", "knapsack_n1000", "knapsack_n1600",
        "knapsack_n2500", "knapsack_n4000", "knapsack_n10000"
    };
    int numFolders = 15;

    const string base = "knapsack_dataset_students/";

    out.open("results_all.csv");
    out << "instance_id,n,W,top_ms,bottom_ms,top_value,bottom_value,status\n";

    for (int fi = 0; fi < numFolders; fi++)
    {
        string folder = folders[fi];
        string suffix = folder.substr(9);   // "knapsack_n0010" -> "n0010"

        string instFile  = base + folder + "/instances_" + suffix + ".csv";
        string itemsFile = base + folder + "/items_"     + suffix + ".csv";

        cerr << "Processing " << folder << " ... " << flush;

        //read instances file
        ifstream fin(instFile.c_str());
        if (!fin.is_open())
        {
            cerr << "[instances file not found]" << endl;
            continue;
        }

        numInstances = 0;
        string line;
        getline(fin, line); // header

        while (getline(fin, line))
        {
            if (line.empty()) continue;

            stringstream ss(line);
            string id, family, nStr, repStr, capStr;
            getline(ss, id,      ',');
            getline(ss, family,  ',');
            getline(ss, nStr,    ',');
            getline(ss, repStr,  ',');
            getline(ss, capStr,  ',');

            if (id.empty()) continue;

            strncpy(instances[numInstances].id, id.c_str(), 19);
            instances[numInstances].id[19] = '\0';
            instances[numInstances].capacity = atoi(capStr.c_str());
            numInstances++;
        }
        fin.close();

        //read items file, stream per instance
        ifstream fit(itemsFile.c_str());
        if (!fit.is_open())
        {
            cerr << "[items file not found]" << endl;
            continue;
        }

        getline(fit, line); // header

        string currentId = "";
        int itemCount = 0;

        while (getline(fit, line))
        {
            if (line.empty()) continue;

            stringstream ss(line);
            string id, idxStr, wStr, pStr;
            getline(ss, id,     ',');
            getline(ss, idxStr, ',');
            getline(ss, wStr,   ',');
            getline(ss, pStr,   ',');

            if (id.empty()) continue;

            if (id != currentId)
            {
                if (currentId != "")
                {
                    processInstance(currentId.c_str(), itemCount);
                }
                currentId = id;
                itemCount = 0;
            }

            if (itemCount < MAX_N)
            {
                items[itemCount].id     = atoi(idxStr.c_str());
                items[itemCount].weight = atoi(wStr.c_str());
                items[itemCount].profit = atoi(pStr.c_str());
                itemCount++;
            }
        }
        if (currentId != "")
        {
            processInstance(currentId.c_str(), itemCount);
        }
        fit.close();

        cerr << "done" << endl;
    }

    out.close();
    cerr << "Done. Results are in results_all.csv" << endl;
    return 0;
}
