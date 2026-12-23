#include "../src/experiment.h"
#include <cassert>

using namespace std;
// ===== Tests: run with --test =====
Record r(uint64_t id, int ttl=30) {return {id,id,123456,100,100+ttl,Channel::APP,Status::ACTIVE};}
void common(OtpStore& s) {
    assert(s.sweep(100)==0);
    assert(s.verify(1,123456,100)==Result::NOT_FOUND);
    assert(!s.revoke(1));
    assert(s.issue(r(1)));
    assert(!s.issue(r(1)));
    assert(s.verify(1,0,100)==Result::INVALID);
    assert(s.verify(1,123456,99)==Result::INVALID);
    assert(s.verify(1,123456,100)==Result::VALID);
    assert(s.verify(1,123456,101)==Result::INVALID);
    assert(!s.revoke(1));
    assert(s.verify(1,123456,130)==Result::EXPIRED);
    assert(s.issue(r(2)));
    assert(s.revoke(2)); assert(!s.revoke(2));
    assert(s.verify(2,123456,110)==Result::INVALID);
    assert(s.sweep(129)==0); assert(s.sweep(130)==2);
    assert(s.size()==0 && s.sweep(130)==0);
    assert(s.verify(1,123456,130)==Result::NOT_FOUND);
    assert(!s.issue(r(3,29))); assert(!s.issue(r(3,601)));
    assert(s.issue(r(0))); // ID zero is valid and must not mean EMPTY
    assert(s.sweep(130)==1);
}
void hashTests() {
    // These two IDs collide at capacity 16. Deleting the first must not
    // stop the search for the second.
    HashStore collision;
    assert(collision.issue(r(1,30)));
    assert(collision.issue(r(17,300)));
    assert(collision.sweep(130)==1);
    assert(collision.verify(17,123456,131)==Result::VALID);
    assert(collision.issue(r(33,300)));
    HashStore hash;
    auto initial=hash.capacity();
    for(unsigned i=1;i<=500;++i) assert(hash.issue(r(i,i%2?30:300)));
    assert(hash.capacity()>initial && hash.size()==500);
    assert(hash.sweep(130)==250 && hash.tombstones()==250);
    for(unsigned i=2;i<=500;i+=2)
        assert(hash.verify(i,123456,131)==Result::VALID);
    for(unsigned i=501;i<=1200;++i) assert(hash.issue(r(i,300)));
    for(unsigned i=501;i<=1200;++i)
        assert(hash.verify(i,123456,131)==Result::VALID);
    assert(hash.sweep(400)==950 && hash.size()==0);
}
void heapTests() {
    HeapStore heap;
    for(unsigned i=100;i>=1;--i) assert(heap.issue(r(i,i%2 ? 30:300)));
    assert(heap.sweep(130)==50 && heap.size()==50);
    for(unsigned i=2;i<=100;i+=2) assert(heap.verify(i,123456,131)==Result::VALID);
    assert(heap.sweep(400)==50);
}
void crossCheck(const string& data,const string& trace) {
    ListStore l; HashStore h; HeapStore p;
    for(const auto& rec:loadRecords(data)) {
        auto a=l.issue(rec),b=h.issue(rec),c=p.issue(rec); assert(a&&a==b&&b==c);
    }
    for(const auto& o:loadTrace(trace)) {
        auto a=applyOperation(l,o),b=applyOperation(h,o),c=applyOperation(p,o);
        assert(a==b && b==c);
        assert(l.size()==h.size() && h.size()==p.size());
    }
    auto a=l.sweep(2000000000),b=h.sweep(2000000000),c=p.sweep(2000000000);
    assert(a==b && b==c && l.size()==0 && h.size()==0 && p.size()==0);
}
void runTests() {
    for(auto name:{"list","hash","heap"}) {auto s=makeStore(name); common(*s);}
    hashTests(); heapTests();
    for(auto mix:{"A","B","C"}) crossCheck("data_scripts/samples/otps_20.csv",
        string("data_scripts/samples/trace_20_")+mix+".csv");
    cout<<"PASS: all structures, edge cases, matching trace results\n";
}


int main(int argc, char** argv) {
    runTests();
    if (argc == 3) {
        crossCheck(argv[1], argv[2]);
        cout << "PASS: additional trace\n";
    }
}
