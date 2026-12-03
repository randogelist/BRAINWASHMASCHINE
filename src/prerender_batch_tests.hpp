#pragma once
#include "prerender_batch.hpp"
#include <atomic>
#include <chrono>
#include <ostream>
#include <stdexcept>
#include <thread>

namespace prerender_batch_tests {
struct Task { int index=0; };
struct Result { int index=-1; };

inline bool run(std::ostream& out) {
    using namespace std::chrono;
    using Pool=prerender_batch::Pool<Task,Result>;
    bool ok=true; int checks=0;
    auto ck=[&](bool x,const char* name){++checks;if(!x){ok=false;out<<"PRERENDER_BATCH_FAIL="<<name<<'\n';}};
    try {
        Pool pool;
        bool rejected=false;
        try {pool.start(0,1,[](Task t){return Result{t.index};});}
        catch(const std::invalid_argument&) {rejected=true;}
        ck(rejected,"INVALID_CONFIGURATION");

        std::atomic<int> started{0},active{0},peak{0};
        std::atomic<bool> release{false},releaseFirst{false};
        pool.start(2,4,[&](Task t) {
            const int n=++active;int old=peak.load();
            while(old<n&&!peak.compare_exchange_weak(old,n)){}
            ++started;
            const auto limit=steady_clock::now()+seconds(3);
            while(!release.load()&&steady_clock::now()<limit)std::this_thread::yield();
            // Slot zero waits until a later completion has been consumed.
            // This verifies that the queue makes no ordering assumption.
            if(t.index==0)while(!releaseFirst.load()&&steady_clock::now()<limit)std::this_thread::yield();
            --active;return Result{t.index};
        });
        bool submitted=true;
        for(int i=0;i<4;++i)submitted=pool.submit(Task{i})&&submitted;
        const bool full=!pool.submit(Task{4})&&pool.outstanding()==4;
        const auto startDeadline=steady_clock::now()+seconds(2);
        while(started.load()<2 && steady_clock::now()<startDeadline)std::this_thread::yield();
        ck(submitted&&full,"BOUNDED_INFLIGHT");
        ck(started.load()>=2&&peak.load()<=2,"WORKER_LIMIT_AND_PARALLELISM");
        release=true;
        bool seen[4]={false,false,false,false};int count=0,first=-1;Result r;
        const auto doneDeadline=steady_clock::now()+seconds(4);
        while(count<4&&steady_clock::now()<doneDeadline) {
            if(pool.pop(r)) {
                if(r.index<0||r.index>=4||seen[r.index]) {ok=false;break;}
                if(count==0){first=r.index;releaseFirst=true;}
                seen[r.index]=true;++count;
            } else std::this_thread::yield();
        }
        ck(count==4&&pool.outstanding()==0&&!pool.failed(),"INDEXED_RESULTS_EXACTLY_ONCE");
        ck(first>0,"OUT_OF_ORDER_COMPLETION");
        releaseFirst=true;
        pool.stop();

        std::atomic<bool> cancel{false};std::atomic<int> entered{0};
        pool.start(2,2,[&](Task t) {
            ++entered;const auto limit=steady_clock::now()+seconds(3);
            while(!cancel.load()&&steady_clock::now()<limit)std::this_thread::yield();
            return Result{t.index};
        });
        const bool queued=pool.submit(Task{5})&&pool.submit(Task{6});
        const auto enteredDeadline=steady_clock::now()+seconds(2);
        while(entered.load()==0&&steady_clock::now()<enteredDeadline)std::this_thread::yield();
        cancel=true;pool.stop();
        ck(queued&&entered.load()>0&&pool.outstanding()==0&&!pool.pop(r),"COOPERATIVE_CANCEL");

        pool.start(1,1,[](Task)->Result {throw std::runtime_error("test failure");});
        const bool exceptionQueued=pool.submit(Task{7});
        const auto failureDeadline=steady_clock::now()+seconds(3);
        while(!pool.failed()&&steady_clock::now()<failureDeadline)std::this_thread::yield();
        ck(exceptionQueued&&pool.failed(),"WORKER_EXCEPTION_REPORTED");
        pool.stop();

        pool.start(1,1,[](Task t){return Result{t.index};});
        const bool restartQueued=pool.submit(Task{8});
        bool got=false;const auto restartDeadline=steady_clock::now()+seconds(3);
        while(!(got=pool.pop(r))&&steady_clock::now()<restartDeadline)std::this_thread::yield();
        ck(restartQueued&&got&&r.index==8&&!pool.failed(),"RESTART_AFTER_FAILURE");
        pool.stop();
    } catch(const std::exception& e) {
        ok=false;out<<"PRERENDER_BATCH_EXCEPTION="<<e.what()<<'\n';
    } catch(...) {ok=false;out<<"PRERENDER_BATCH_EXCEPTION=unknown\n";}
    out<<"PRERENDER_BATCH_TEST="<<(ok?"PASS":"FAIL")<<" CHECKS="<<checks<<'\n';
    return ok;
}
}
