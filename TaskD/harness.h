#pragma once
#include "checker.h"
#include <chrono>
#include <functional>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/resource.h>
#include <poll.h>

#include <signal.h>
#include <cstring>


typedef pair<long long, vector<int>> Sol;

typedef function<Sol(const vector<long long>&, const vector<long long>&, long long)> Algo;

struct Run {
    string status = "ok";
    double ms = 0;

long long val = 0;
    vector<int> items;
    long kb = 0;
};

static double secSince(chrono::steady_clock::time_point t){

    return chrono::duration<double>(chrono::steady_clock::now() - t).count();
}

static long maxRss(){
    
    struct rusage u;
    
    getrusage(RUSAGE_SELF, &u);
    return u.ru_maxrss;
}

static long vmNow(){
    
    long pages = 0;
    FILE* f = fopen("/proc/self/statm", "r");
    
    if (f) { if(fscanf(f, "%ld", &pages) != 1) pages = 0; fclose(f); }
    return pages * sysconf(_SC_PAGESIZE);
}

static void wr(int fd, const void* p, size_t len){
    const char* c = (const char*)p;
    
    while (len > 0){
        ssize_t k = write(fd, c, len);
    
        if(k <= 0) return;
        c += k;
        len -= k;
    }
}

Run runOnce(Algo f,const Inst& in,double tmax,long memMB)
{
    Run r;
    
    int fd[2];
    if (pipe(fd) < 0) { r.status = "crash"; return r; }

    
    pid_t pid = fork();
    if(pid == 0){
    
        close(fd[0]);
        
        if (memMB > 0){
            struct rlimit lim;
            lim.rlim_cur = lim.rlim_max = (rlim_t)(vmNow() + memMB * 1024L * 1024L);
        
            setrlimit(RLIMIT_AS, &lim);
        }
        try {
            long b0 = maxRss();
            auto t0 = chrono::steady_clock::now();
            
            Sol s = f(in.w, in.p, in.cap);
            double ms = secSince(t0) * 1000.0;
            
            long extra = maxRss() - b0;
            
            if(extra < 0) extra = 0;
            long long cnt = s.second.size();
            wr(fd[1], &ms, sizeof ms);
            
            wr(fd[1], &s.first, sizeof s.first);
            wr(fd[1], &extra, sizeof extra);
            wr(fd[1], &cnt, sizeof cnt);
            
            if (cnt > 0) wr(fd[1], s.second.data(), cnt * sizeof(int));
            _exit(0);
        }
        catch (bad_alloc&) { _exit(3); }
        catch (int) { _exit(5); }
        catch (...) { _exit(4); }
    }

    close(fd[1]);
    string buf;
    bool late = false;
    auto start = chrono::steady_clock::now();
   
    while(true){
    
        if (secSince(start) > tmax) { late = true; break; }
        struct pollfd pf;
        pf.fd = fd[0]; pf.events = POLLIN; pf.revents = 0;
        int pr = poll(&pf, 1, 20);
        
        if(pr > 0){
            char tmp[65536];
            ssize_t k = read(fd[0], tmp, sizeof tmp);
        
            if (k <= 0) break;
            buf.append(tmp, k);
        }
    }
    
    if(late) kill(pid, SIGKILL);
    close(fd[0]);
    int st = 0;
    waitpid(pid, &st, 0);

    if (late) { r.status = "timeout"; return r; }

    long long cnt = 0;
    size_t head = sizeof(double) + sizeof(long long) + sizeof(long) + sizeof(long long);
    if(buf.size() >= head){
        const char* c = buf.data();
        memcpy(&cnt, c + head - sizeof cnt, sizeof cnt);
    }
    if (buf.size() < head || buf.size() != head + cnt * sizeof(int)){
        
        if(WIFEXITED(st) && WEXITSTATUS(st) == 5) r.status = "unsupported";
       
        else if (WIFEXITED(st) && WEXITSTATUS(st) == 3) r.status = "memory";
        
        
        else if(WIFSIGNALED(st) && WTERMSIG(st) == SIGKILL) r.status = "memory";
        
        else r.status = "crash";
        
        
        return r;
    }

    const char* c = buf.data();
    memcpy(&r.ms, c, sizeof(double)); c += sizeof(double);
    memcpy(&r.val, c, sizeof(long long)); c += sizeof(long long);
  
    memcpy(&r.kb, c, sizeof(long)); c += sizeof(long);
    c += sizeof(long long);
    
    r.items.resize(cnt);
    
    if (cnt > 0) memcpy(r.items.data(), c, cnt * sizeof(int));
    return r;
}

Run bench(Algo f, const Inst& in, int reps, double tmax, long memMB){
    
    Run tot;
    double sum = 0;
    
    for(int i = 0; i < reps; i++){
    
        Run r = runOnce(f, in, tmax, memMB);
        
        if (r.status != "ok") return r;
        
        if(i == 0) tot = r;
        tot.kb = max(tot.kb, r.kb);
        sum += r.ms;
        
        if (i == 0 && r.ms > 1000) reps = 1;
    }
    tot.ms = sum / reps;
    return tot;
}

struct GRun {
    
FracRes res;
    double us = 0;
};



GRun timeGreedy(const Inst& in, int s, int reps){
    GRun g;

    double sum = 0;
    for(int i = 0; i < reps; i++){
    
        auto t0 = chrono::steady_clock::now();
       
        FracRes r = greedyFrac(in.w, in.p, in.cap, s);
        sum += secSince(t0) * 1e6;
        
        if (i == reps - 1) g.res = r;
    }
 
    
    g.us = sum / reps;
    return g;
}
