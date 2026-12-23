#pragma once
// Supporting helpers required by the rubric: CSV, clock, OS memory, benchmark.
// Include OS headers before using namespace std (Windows byte name conflict).
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>
#else
#include <sys/resource.h>
#endif
#include "structures.h"
#include <string>
#include <stdexcept>
#include <limits>
#include <cstdlib>

using namespace std;
inline uint64_t parseUnsigned(const string& s) {
    if (s.empty() || s.find_first_not_of("0123456789") != string::npos)
        throw runtime_error("Expected unsigned integer: " + s);
    return stoull(s);
}
inline int64_t parseTime(const string& s) {
    auto u = parseUnsigned(s);
    if (u > static_cast<uint64_t>(numeric_limits<int64_t>::max()))
        throw runtime_error("Timestamp out of range");
    return static_cast<int64_t>(u);
}
inline uint32_t parseCode(const string& s) {
    if (s.size() != 6) throw runtime_error("OTP code must contain six digits");
    return static_cast<uint32_t>(parseUnsigned(s));
}
inline Channel parseChannel(const string& s) {
    if (s=="SMS") return Channel::SMS;
    if (s=="EMAIL") return Channel::EMAIL;
    if (s=="APP") return Channel::APP;
    throw runtime_error("Invalid channel: " + s);
}
inline Status parseStatus(const string& s) {
    if (s=="ACTIVE") return Status::ACTIVE;
    if (s=="USED") return Status::USED;
    if (s=="REVOKED") return Status::REVOKED;
    throw runtime_error("Invalid status: " + s);
}
inline bool validRecord(const Record& r) {
    return r.code <= 999999 && r.issued_ts >= 0 && r.expiry_ts >= r.issued_ts &&
           r.expiry_ts - r.issued_ts >= 30 && r.expiry_ts - r.issued_ts <= 600;
}
inline const char* resultName(Result r) {
    switch(r) {
        case Result::VALID: return "VALID";
        case Result::INVALID: return "INVALID";
        case Result::EXPIRED: return "EXPIRED";
        case Result::NOT_FOUND: return "NOT_FOUND";
    }
    return "UNKNOWN";
}
#include <memory>
inline unique_ptr<OtpStore> makeStore(const string& name) {
    if(name=="list") return make_unique<ListStore>();
    if(name=="hash") return make_unique<HashStore>();
    if(name=="heap") return make_unique<HeapStore>();
    throw runtime_error("Structure must be list, hash or heap");
}
// ===== CSV =====
#include <fstream>
#include <sstream>
#include <vector>
#include <array>

enum class Op : uint8_t { ISSUE, VERIFY, REVOKE, SWEEP };
struct Operation { Op kind{}; int64_t now{}; Record record{}; };
inline vector<string> fields(string s) {
    if (!s.empty() && s.back()=='\r') s.pop_back();
    vector<string> f; stringstream ss(s); string part;
    while (getline(ss, part, ',')) f.push_back(part);
    if (!s.empty() && s.back()==',') f.emplace_back();
    return f;
}
inline Record decodeRecord(const vector<string>& f, size_t i) {
    if (f.size()!=i+7) throw runtime_error("Malformed record row");
    Record r{parseUnsigned(f[i]),parseUnsigned(f[i+1]),parseCode(f[i+2]),
        parseTime(f[i+3]),parseTime(f[i+4]),parseChannel(f[i+5]),parseStatus(f[i+6])};
    if (!validRecord(r)) throw runtime_error("Invalid record TTL or fields");
    return r;
}
inline vector<Record> loadRecords(const string& path) {
    ifstream in(path); if (!in) throw runtime_error("Cannot open " + path);
    string line; if (!getline(in,line) ||
        fields(line)!=fields("otp_id,user_id,code,issued_ts,expiry_ts,channel,status"))
        throw runtime_error("Invalid dataset header");
    vector<Record> v;
    while(getline(in,line)) if(!line.empty()) v.push_back(decodeRecord(fields(line),0));
    return v;
}
inline vector<Operation> loadTrace(const string& path) {
    ifstream in(path); if(!in) throw runtime_error("Cannot open "+path);
    string line; if(!getline(in,line) ||
        fields(line)!=fields("op,now,otp_id,user_id,code,issued_ts,expiry_ts,channel,status"))
        throw runtime_error("Invalid trace header");
    vector<Operation> v;
    while(getline(in,line)) {
        auto f=fields(line); if(f.size()!=9) throw runtime_error("Malformed trace row");
        Operation o; o.now=parseTime(f[1]);
        if(f[0]=="issue") {o.kind=Op::ISSUE; o.record=decodeRecord(f,2);}
        else if(f[0]=="verify"){o.kind=Op::VERIFY; o.record.otp_id=parseUnsigned(f[2]); o.record.code=parseCode(f[4]);}
        else if(f[0]=="revoke"){o.kind=Op::REVOKE; o.record.otp_id=parseUnsigned(f[2]);}
        else if(f[0]=="sweep") o.kind=Op::SWEEP;
        else throw runtime_error("Unknown trace operation");
        v.push_back(o);
    }
    return v;
}

// ===== REPLAY =====
inline uint64_t applyOperation(OtpStore& s,const Operation& o) {
    switch(o.kind) {
        case Op::ISSUE: return s.issue(o.record);
        case Op::VERIFY: return static_cast<uint64_t>(s.verify(o.record.otp_id,o.record.code,o.now));
        case Op::REVOKE: return s.revoke(o.record.otp_id);
        case Op::SWEEP: return s.sweep(o.now);
    }
    throw runtime_error("Unknown operation");
}

// ===== PEAK_MEMORY =====
#ifdef _WIN32
inline double peakRamMB() {
    PROCESS_MEMORY_COUNTERS counters{};
    if(!GetProcessMemoryInfo(GetCurrentProcess(),&counters,sizeof(counters))) return -1.0;
    return static_cast<double>(counters.PeakWorkingSetSize)/(1024.0*1024.0);
}
#else
inline double peakRamMB() {
    rusage usage{};
    if(getrusage(RUSAGE_SELF,&usage)!=0) return -1.0;
#ifdef __APPLE__
    return static_cast<double>(usage.ru_maxrss)/(1024.0*1024.0);
#else
    return static_cast<double>(usage.ru_maxrss)/1024.0;
#endif
}
#endif

// ===== BENCHMARK =====
#include <chrono>
#include <iomanip>
#include <iostream>
using Clock=chrono::steady_clock;
inline double millis(Clock::duration t) {
    return chrono::duration<double,milli>(t).count();
}
struct BenchResult {
    double bulkMs{}, mixedMs{}, opMs[4]{};
    size_t opCount[4]{}, logicalPeak{}, finalSize{};
    uint64_t digest=1469598103934665603ULL;
    double peakMB{};
};
inline BenchResult benchmark(const string& name,const string& data,const string& trace) {
    // Loading CSVs is not timed; each worker starts with a fresh empty store.
    auto records=loadRecords(data); auto ops=loadTrace(trace);
    auto store=makeStore(name); BenchResult r;
    auto t=Clock::now();
    for(const auto& rec:records) if(!store->issue(rec)) throw runtime_error("Duplicate dataset ID");
    r.bulkMs=millis(Clock::now()-t);
    r.logicalPeak=store->memoryBytes();
    t=Clock::now();
    for(const auto& op:ops) {
        auto start=Clock::now(); auto value=applyOperation(*store,op); auto stop=Clock::now();
        auto idx=static_cast<size_t>(op.kind);
        r.opMs[idx]+=millis(stop-start); ++r.opCount[idx];
        r.digest^=value; r.digest*=1099511628211ULL;
        r.digest^=store->size(); r.digest*=1099511628211ULL;
        auto bytes=store->memoryBytes(); if(bytes>r.logicalPeak) r.logicalPeak=bytes;
    }
    r.mixedMs=millis(Clock::now()-t);
    r.finalSize=store->size(); r.peakMB=peakRamMB();
    if(r.peakMB<0) throw runtime_error("OS peak memory measurement failed");
    return r;
}

void printRow(ostream& out,const BenchResult& r) {
    out<<fixed<<setprecision(6)<<r.bulkMs<<','<<r.mixedMs;
    for(double x:r.opMs) out<<','<<x;
    out<<','<<r.logicalPeak<<','<<r.peakMB;
    for(auto x:r.opCount) out<<','<<x;
    out<<','<<r.finalSize<<','<<r.digest<<'\n';
}
const char* csvHeader="bulk_ms,mixed_ms,issue_ms,verify_ms,revoke_ms,sweep_ms,logical_peak_bytes,peak_ram_mb,issue_count,verify_count,revoke_count,sweep_count,final_size,digest\n";
int full() {
#ifdef _WIN32
    return system("python benchmarks/run.py --exe ./otp_bench.exe");
#else
    return system("python3 benchmarks/run.py --exe ./otp_bench");
#endif
}
void one(const string& name,const string& data,const string& trace,const string& out) {
    auto r=benchmark(name,data,trace); cout<<csvHeader; printRow(cout,r);
    if(!out.empty()) {ofstream f(out); if(!f) throw runtime_error("Unable to write CSV");
        f<<csvHeader; printRow(f,r);}
}
