#include "benchmark.hpp"
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <limits>
void printRow(std::ostream& out,const BenchResult& r) {
    out<<std::fixed<<std::setprecision(6)<<r.bulkMs<<','<<r.mixedMs;
    for(double x:r.opMs) out<<','<<x;
    out<<','<<r.logicalPeak<<','<<r.peakMB;
    for(auto x:r.opCount) out<<','<<x;
    out<<','<<r.finalSize<<','<<r.digest<<'\n';
}
const char* csvHeader="bulk_ms,mixed_ms,issue_ms,verify_ms,revoke_ms,sweep_ms,logical_peak_bytes,peak_ram_mb,issue_count,verify_count,revoke_count,sweep_count,final_size,digest\n";
void interactive(const std::string& name,const std::string& file) {
    auto s=makeStore(name);
    if(!file.empty()) for(auto& r:loadRecords(file))
        if(!s->issue(r)) throw std::runtime_error("Duplicate dataset ID");
    std::cout<<"Loaded "<<s->size()<<" records into "<<name<<"\n"
        <<"Commands:\n issue ID USER CODE ISSUED TTL SMS|EMAIL|APP\n"
        <<" verify ID CODE NOW\n revoke ID\n sweep NOW\n stats\n quit\n"
        <<"Use dataset epoch 1800000000 for sample queries.\n";
    std::string line;
    while(std::cout<<"otp> " && std::getline(std::cin,line)) {
        try {
            std::istringstream in(line); std::string op,id,user,code,when,ttl,channel,extra;
            if(!(in>>op)) continue;
            if(op=="quit"||op=="exit") break;
            if(op=="issue" && (in>>id>>user>>code>>when>>ttl>>channel) && !(in>>extra)) {
                auto now=parseTime(when), t=parseTime(ttl);
                if(t<30||t>600||now>std::numeric_limits<std::int64_t>::max()-t)
                    throw std::runtime_error("TTL must be 30..600 seconds and timestamp in range");
                Record r{parseUnsigned(id),parseUnsigned(user),parseCode(code),now,now+t,parseChannel(channel),Status::ACTIVE};
                std::cout<<(s->issue(r)?"ISSUED":"REJECTED")<<'\n';
            } else if(op=="verify" && (in>>id>>code>>when) && !(in>>extra)) {
                std::cout<<resultName(s->verify(parseUnsigned(id),parseCode(code),parseTime(when)))<<'\n';
            } else if(op=="revoke" && (in>>id) && !(in>>extra)) {
                std::cout<<(s->revoke(parseUnsigned(id))?"REVOKED":"NOT ACTIVE / NOT FOUND")<<'\n';
            } else if(op=="sweep" && (in>>when) && !(in>>extra)) {
                std::cout<<"Removed "<<s->sweep(parseTime(when))<<'\n';
            } else if(op=="stats" && !(in>>extra)) {
                std::cout<<"Records: "<<s->size()<<" | Logical bytes: "<<s->memoryBytes()<<'\n';
            } else std::cout<<"Invalid command or arguments. See command list above.\n";
        } catch(const std::exception& e) {std::cout<<"Error: "<<e.what()<<'\n';}
    }
}
int full() {
#ifdef _WIN32
    return std::system("python benchmarks/run.py --exe ./otp_bench.exe");
#else
    return std::system("python3 benchmarks/run.py --exe ./otp_bench");
#endif
}
void one(const std::string& name,const std::string& data,const std::string& trace,const std::string& out) {
    auto r=benchmark(name,data,trace); std::cout<<csvHeader; printRow(std::cout,r);
    if(!out.empty()) {std::ofstream f(out); if(!f) throw std::runtime_error("Unable to write CSV");
        f<<csvHeader; printRow(f,r);}
}
std::string prompt(const char* label) {
    std::cout<<label; std::string s; std::getline(std::cin,s); return s;
}
void menu() {
    std::string data="data_scripts/samples/otps_20.csv";
    while(std::cin) {
        std::cout<<"\n=== OTP Expiry Management ===\nDataset: "<<data
          <<"\n1. Load dataset\n2. Full benchmark (generated data)\n3. Run one structure / export CSV"
          <<"\n4. Interactive store\n0. Exit\n";
        auto choice=prompt("Choice: ");
        try {
            if(choice=="0"||!std::cin) break;
            if(choice=="1") {auto p=prompt("CSV path: "); auto rows=loadRecords(p); data=p; std::cout<<rows.size()<<" records ready\n";}
            else if(choice=="2") {if(full()!=0) std::cout<<"Benchmark failed. Generate datasets first.\n";}
            else if(choice=="3") {auto s=prompt("list/hash/heap: "); auto t=prompt("Trace path: ");
                auto o=prompt("Export CSV path (blank to skip): "); one(s,data,t,o);}
            else if(choice=="4") {auto s=prompt("list/hash/heap: "); interactive(s,data);}
            else std::cout<<"Choose 0-4.\n";
        } catch(const std::exception& e) {std::cout<<"Error: "<<e.what()<<'\n';}
    }
}
int main(int argc,char** argv) {
    try {
        if(argc==1) {menu(); return 0;}
        std::string flag=argv[1];
        if(flag=="--worker" && argc==5) {printRow(std::cout,benchmark(argv[2],argv[3],argv[4])); return 0;}
        if(flag=="--full" && argc==2) return full()==0?0:1;
        if(flag=="--one" && (argc==5||argc==6)) {one(argv[2],argv[3],argv[4],argc==6?argv[5]:"");return 0;}
        if(flag=="--interactive" && (argc==3||argc==4)) {interactive(argv[2],argc==4?argv[3]:"");return 0;}
        if(flag=="--load" && argc==3) {std::cout<<"Valid records: "<<loadRecords(argv[2]).size()<<'\n';return 0;}
        std::cout<<"Usage: otp_bench [--full | --load DATA | --one list|hash|heap DATA TRACE [EXPORT.csv]"
                 <<" | --interactive list|hash|heap [DATA]]\n";
        return flag=="--help"?0:2;
    } catch(const std::exception& e) {std::cerr<<"Error: "<<e.what()<<'\n';return 1;}
}
