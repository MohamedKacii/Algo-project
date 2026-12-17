#pragma once
#include "greedy.h"

#include <cmath>

bool check01(const Inst& in,long long val,const vector<int>& items,string& why){
    vector<char> used(in.n,0);
    long long tw=0,tp=0;
    
    for(int k=0;k<(int)items.size();k++){
        
        int i=items[k];
        
        if(i<0 || i>=in.n){ why="bad index"; return false; }
        if(used[i]){ why="twice"; return false; }
        used[i]=1;
        tw+=in.w[i];
        tp+=in.p[i];
    }
    if(tw>in.cap){ why="too heavy"; return false; }
    if(tp!=val){ why="value wrong"; return false; }
    return true;
}




bool checkFrac(const Inst& in,const FracRes& r,string& why)




{
    vector<char> used(in.n,0);
    double tw=0,tp=0;
    for(int k=0;k<(int)r.taken.size();k++){
        int i=r.taken[k].first;
        double f=r.taken[k].second;
        if(i<0 || i>=in.n){ why="bad index"; return false; }
        if(used[i]){ why="twice"; return false; }
        if(f<=0 || f>1+1e-9){ why="bad fraction"; return false; }
        used[i]=1;
        tw+=in.w[i]*f;
        tp+=in.p[i]*f;
    }
    if(tw>in.cap+1e-6){ why="too heavy"; return false; }



    
    if(fabs(tp-r.val)>1e-6*max(1.0,fabs(tp))){ why="value wrong"; return false; }
    return true;
}

long long refDP(const Inst& in){
    if((double)in.n*in.cap>6e8) return -1;
    vector<long long> best(in.cap+1,0);



    
    for(int i=0;i<in.n;i++)
        for(long long c=in.cap;c>=in.w[i];c--)

            
            best[c]=max(best[c],best[c-in.w[i]]+in.p[i]);
    return best[in.cap];
}

double refFrac(const Inst& in){
    return greedyFrac(in.w,in.p,in.cap,3).val;
}
