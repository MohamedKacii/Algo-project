#pragma once
#include "harness.h"

#include "dp.h"
#include "dfs.h"

#include "bfs.h"


vector<pair<string, Algo>> allAlgos(){

    vector<pair<string, Algo>> v;
    v.push_back({"dfs_rec", dfsRec});
    v.push_back({"dfs_iter", dfsIter});
    
    v.push_back({"bfs", bfs});
    v.push_back({"dp_td", dpTD});
    v.push_back({"dp_bu", dpBU});
    
    return v;




}
