#pragma once
// Host qualification only. Mirrors the existing synchronous ComputeExecutor
// contract with one persistent real thread, never an ESP32 timing emulator.
#include "visions/compute.h"
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <thread>
#if defined(__linux__)
#include <pthread.h>
#include <sched.h>
#endif
namespace rooflab {
class JoinedExecutor final:public visions::ComputeExecutor {
 static void require(bool ok,const char* why){if(!ok){std::fprintf(stderr,"JOINED EXECUTOR FAIL: %s\n",why);std::abort();}}
 const std::thread::id owner_=std::this_thread::get_id();
 mutable std::mutex mutex_;std::condition_variable ready_,done_;
 Function function_=nullptr;void* context_=nullptr;unsigned first_=0,last_=0;
 bool pending_=false,finished_=true,stop_=false;
 std::atomic<bool> busy_{false},different_{false};std::atomic<unsigned> workerJobs_{0};
 uint64_t callerNs_=0,workerNs_=0,joinNs_=0;
 using Clock=std::chrono::steady_clock;
 static uint64_t nanoseconds(Clock::time_point start){return uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-start).count());}
 std::thread thread_;
public:
 struct Counters {unsigned jobs;uint64_t callerNs,workerNs,joinNs;};
 unsigned calls=0;
 explicit JoinedExecutor(int workerCpu=-1):thread_([this,workerCpu]{
#if defined(__linux__)
  if(workerCpu>=0){cpu_set_t set;CPU_ZERO(&set);CPU_SET(workerCpu,&set);require(!pthread_setaffinity_np(pthread_self(),sizeof(set),&set),"worker CPU affinity");}
#else
  (void)workerCpu;
#endif
  for(;;){std::unique_lock<std::mutex> lock(mutex_);ready_.wait(lock,[this]{return pending_||stop_;});if(stop_)return;
   const auto function=function_;void* context=context_;const auto first=first_,last=last_;pending_=false;busy_=true;different_=std::this_thread::get_id()!=owner_;
   lock.unlock();const auto begin=Clock::now();function(context,first,last);workerNs_+=nanoseconds(begin);++workerJobs_;lock.lock();busy_=false;finished_=true;done_.notify_one();
  }
 }){}
 ~JoinedExecutor()override{{std::lock_guard<std::mutex> lock(mutex_);stop_=true;ready_.notify_one();}thread_.join();}
 void forRows(unsigned rows,Function function,void* context)override{
  require(std::this_thread::get_id()==owner_,"submission left owner thread");require(function,"null row callback");
  if(rows<2){if(rows)function(context,0,rows);return;}
  const unsigned split=rows/2;
  {std::lock_guard<std::mutex> lock(mutex_);require(finished_&&!pending_&&!busy_,"live previous job");function_=function;context_=context;first_=split;last_=rows;finished_=false;pending_=true;ready_.notify_one();}
  const auto begin=Clock::now();function(context,0,split);callerNs_+=nanoseconds(begin);
  const auto join=Clock::now();
  std::unique_lock<std::mutex> lock(mutex_);
  require(done_.wait_for(lock,std::chrono::seconds(10),[this]{return finished_;}),"bounded host join timed out");
  joinNs_+=nanoseconds(join);
  require(!busy_,"job still live after join");function_=nullptr;context_=nullptr;++calls;
 }
 bool idle()const{std::lock_guard<std::mutex> lock(mutex_);return finished_&&!pending_&&!busy_.load();}
 Counters counters()const{std::lock_guard<std::mutex> lock(mutex_);require(finished_&&!pending_&&!busy_,"reading counters before join");return {workerJobs_,callerNs_,workerNs_,joinNs_};}
 unsigned workerJobs()const{return workerJobs_.load();}
 bool distinctThread()const{return different_.load();}
};
}
