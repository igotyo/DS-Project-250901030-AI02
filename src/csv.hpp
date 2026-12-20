#pragma once
#include "record.hpp"
#include <fstream>
#include <sstream>
#include <vector>
#include <array>

enum class Op : std::uint8_t { ISSUE, VERIFY, REVOKE, SWEEP };
struct Operation { Op kind{}; std::int64_t now{}; Record record{}; };
inline std::vector<std::string> fields(std::string s) {
    if (!s.empty() && s.back()=='\r') s.pop_back();
    std::vector<std::string> f; std::stringstream ss(s); std::string part;
    while (std::getline(ss, part, ',')) f.push_back(part);
    if (!s.empty() && s.back()==',') f.emplace_back();
    return f;
}
inline Record decodeRecord(const std::vector<std::string>& f, std::size_t i) {
    if (f.size()!=i+7) throw std::runtime_error("Malformed record row");
    Record r{parseUnsigned(f[i]),parseUnsigned(f[i+1]),parseCode(f[i+2]),
        parseTime(f[i+3]),parseTime(f[i+4]),parseChannel(f[i+5]),parseStatus(f[i+6])};
    if (!validRecord(r)) throw std::runtime_error("Invalid record TTL or fields");
    return r;
}
inline std::vector<Record> loadRecords(const std::string& path) {
    std::ifstream in(path); if (!in) throw std::runtime_error("Cannot open " + path);
    std::string line; if (!std::getline(in,line) ||
        fields(line)!=fields("otp_id,user_id,code,issued_ts,expiry_ts,channel,status"))
        throw std::runtime_error("Invalid dataset header");
    std::vector<Record> v;
    while(std::getline(in,line)) if(!line.empty()) v.push_back(decodeRecord(fields(line),0));
    return v;
}
inline std::vector<Operation> loadTrace(const std::string& path) {
    std::ifstream in(path); if(!in) throw std::runtime_error("Cannot open "+path);
    std::string line; if(!std::getline(in,line) ||
        fields(line)!=fields("op,now,otp_id,user_id,code,issued_ts,expiry_ts,channel,status"))
        throw std::runtime_error("Invalid trace header");
    std::vector<Operation> v;
    while(std::getline(in,line)) {
        auto f=fields(line); if(f.size()!=9) throw std::runtime_error("Malformed trace row");
        Operation o; o.now=parseTime(f[1]);
        if(f[0]=="issue") {o.kind=Op::ISSUE; o.record=decodeRecord(f,2);}
        else if(f[0]=="verify"){o.kind=Op::VERIFY; o.record.otp_id=parseUnsigned(f[2]); o.record.code=parseCode(f[4]);}
        else if(f[0]=="revoke"){o.kind=Op::REVOKE; o.record.otp_id=parseUnsigned(f[2]);}
        else if(f[0]=="sweep") o.kind=Op::SWEEP;
        else throw std::runtime_error("Unknown trace operation");
        v.push_back(o);
    }
    return v;
}
