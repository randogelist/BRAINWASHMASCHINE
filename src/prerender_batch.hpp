#pragma once
// Bounded indexed prerender work queue. Each worker owns its renderer.
#include <condition_variable>
#include <cstddef>
#include <deque>
#include <functional>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>
#include "system_resources.hpp"

namespace prerender_batch {
// Task and Result must be movable. At most capacity tasks, including running
// tasks and completed results, can exist until the UI consumes them.
// WORKFLOW[WF05] See workflow/worker_entry.hpp. Keep capacity inclusive of
// queued, running and completed jobs. Workers receive immutable snapshots and
// own their renderers; the caller must cancel render work before stop() joins it.
template<class Task,class Result> class Pool {
    std::mutex mutex_; std::condition_variable cv_;
    std::deque<Task> input_; std::deque<Result> output_;
    std::vector<std::thread> workers_;
    std::function<Result(Task)> work_;
    std::size_t capacity_=0, outstanding_=0;
    bool stopping_=false, failed_=false;
    void loop(std::size_t index) {
        system_resources::configureCurrentWorker(static_cast<unsigned>(index));
        for(;;) {
            Task task;
            {std::unique_lock<std::mutex> lock(mutex_);cv_.wait(lock,[&]{return stopping_||!input_.empty();});
             if(stopping_)return;task=std::move(input_.front());input_.pop_front();}
            try {
                Result result=work_(std::move(task));
                std::lock_guard<std::mutex> lock(mutex_);if(stopping_)return;output_.push_back(std::move(result));
            } catch(...) {std::lock_guard<std::mutex> lock(mutex_);failed_=true;return;}
        }
    }
public:
    Pool()=default; Pool(const Pool&)=delete;Pool& operator=(const Pool&)=delete;
    ~Pool(){stop();}
    void start(std::size_t workers,std::size_t capacity,std::function<Result(Task)> work) {
        stop(); if(workers==0||capacity<workers)throw std::invalid_argument("invalid prerender batch capacity");
        capacity_=capacity;work_=std::move(work);stopping_=false;failed_=false;
        try{for(std::size_t i=0;i<workers;++i)workers_.emplace_back([this,i]{loop(i);});}
        catch(...){stop();throw;}
    }
    bool submit(Task task){std::lock_guard<std::mutex> lock(mutex_);if(stopping_||failed_||outstanding_>=capacity_)return false;
        input_.push_back(std::move(task));++outstanding_;cv_.notify_one();return true;}
    bool pop(Result& result){std::lock_guard<std::mutex> lock(mutex_);if(output_.empty())return false;
        result=std::move(output_.front());output_.pop_front();--outstanding_;return true;}
    void stop(){
        {std::lock_guard<std::mutex> lock(mutex_);stopping_=true;input_.clear();cv_.notify_all();}
        for(auto& t:workers_)if(t.joinable())t.join();workers_.clear();
        {std::lock_guard<std::mutex> lock(mutex_);output_.clear();outstanding_=0;capacity_=0;}
    }
    std::size_t outstanding(){std::lock_guard<std::mutex> lock(mutex_);return outstanding_;}
    bool failed(){std::lock_guard<std::mutex> lock(mutex_);return failed_;}
};
}
