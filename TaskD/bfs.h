#pragma once
#include "harness.h"

struct Node {
    
long long weight;
    long long value;
    unsigned long long taken;

};

Sol bfs(const vector<long long>& w,const vector<long long>& p,long long cap){

    int n=w.size();
    if(n>64) throw 1;

    vector<Node> level;
    
    level.push_back({0,0,0ULL});

    for(int i=0;i<n;i++)
    
    
    {
        vector<Node> next;
        for(int k=0;k<(int)level.size();k++){
    
            Node s=level[k];
            next.push_back(s);
            
             if(s.weight+w[i]<=cap){
                next.push_back({s.weight+w[i], s.value+p[i], s.taken|(1ULL<<i)});
            }
            
        } 
        level=move(next);
    }



    
    
    Node best=level[0];
    
    for(int k=1;k<(int)level.size();k++)
        if(level[k].value>best.value) best=level[k];




    
    vector<int> items;
    
    for(int i=0;i<n;i++)

        if(best.taken&(1ULL<<i)) items.push_back(i);
    return {best.value,items};








    
}
