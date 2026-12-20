#pragma once
#include "stores.hpp"
#include "replay.hpp"
#include "peak_memory.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
using Clock=std::chrono::steady_clock;
inline double millis(Clock::duration t) {
    return std::chrono::duration<double,std::milli>(t).count();
}
struct BenchResult {
    double bulkMs{}, mixedMs{}, opMs[4]{};
    std::size_t opCount[4]{}, logicalPeak{}, finalSize{};
    std::uint64_t digest=1469598103934665603ULL;
    double peakMB{};
};
inline BenchResult benchmark(const std::string& name,const std::string& data,const std::string& trace) {
    // Loading CSVs is not timed; each worker starts with a fresh empty store.
    auto records=loadRecords(data); auto ops=loadTrace(trace);
    auto store=makeStore(name); BenchResult r;
    auto t=Clock::now();
    for(const auto& rec:records) if(!store->issue(rec)) throw std::runtime_error("Duplicate dataset ID");
    r.bulkMs=millis(Clock::now()-t);
    r.logicalPeak=store->memoryBytes();
    t=Clock::now();
    for(const auto& op:ops) {
        auto start=Clock::now(); auto value=apply(*store,op); auto stop=Clock::now();
        auto idx=static_cast<std::size_t>(op.kind);
        r.opMs[idx]+=millis(stop-start); ++r.opCount[idx];
        r.digest^=value; r.digest*=1099511628211ULL;
        r.digest^=store->size(); r.digest*=1099511628211ULL;
        auto bytes=store->memoryBytes(); if(bytes>r.logicalPeak) r.logicalPeak=bytes;
    }
    r.mixedMs=millis(Clock::now()-t);
    r.finalSize=store->size(); r.peakMB=peakRamMB();
    if(r.peakMB<0) throw std::runtime_error("OS peak memory measurement failed");
    return r;
}
