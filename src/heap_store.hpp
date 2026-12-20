#pragma once
#include "otp_store.hpp"
class HeapStore final : public OtpStore {
    std::size_t cap_=16, count_=0;
    Record* a_=new Record[cap_];
    Record* find(std::uint64_t id) {
        // Heap order is by expiry only; intentionally no side index.
        for(std::size_t i=0;i<count_;++i) if(a_[i].otp_id==id) return &a_[i];
        return nullptr;
    }
    static bool less(const Record& a,const Record& b) {
        return a.expiry_ts<b.expiry_ts ||
            (a.expiry_ts==b.expiry_ts && a.otp_id<b.otp_id);
    }
    void swapAt(std::size_t i,std::size_t j) {
        Record temp=a_[i]; a_[i]=a_[j]; a_[j]=temp;
    }
    void grow() {
        Record* fresh=new Record[2*cap_];
        for(std::size_t i=0;i<count_;++i) fresh[i]=a_[i];
        delete[] a_; a_=fresh; cap_*=2;
    }
    void siftUp(std::size_t i) {
        while(i>0) {
            std::size_t parent=(i-1)/2;
            if(!less(a_[i],a_[parent])) break;
            swapAt(i,parent); i=parent;
        }
    }
    void siftDown(std::size_t i) {
        while(2*i+1<count_) {
            std::size_t child=2*i+1, right=child+1;
            if(right<count_ && less(a_[right],a_[child])) child=right;
            if(!less(a_[child],a_[i])) break;
            swapAt(i,child); i=child;
        }
    }
public:
    HeapStore()=default;
    HeapStore(const HeapStore&)=delete;
    HeapStore& operator=(const HeapStore&)=delete;
    ~HeapStore() override {delete[] a_;}
    bool issue(const Record& r) override {
        if(!validRecord(r)||find(r.otp_id)) return false;
        if(count_==cap_) grow();
        a_[count_]=r; ++count_; siftUp(count_-1); return true;
    }
    VerifyResult verify(std::uint64_t id,std::uint32_t code,std::int64_t now) override {
        return check(find(id),code,now);
    }
    bool revoke(std::uint64_t id) override {return markRevoked(find(id));}
    std::size_t sweep(std::int64_t now) override {
        std::size_t removed=0;
        while(count_ && a_[0].expiry_ts<=now) {
            --count_; ++removed;
            if(count_) {a_[0]=a_[count_]; siftDown(0);}
        }
        return removed;
    }
    std::size_t size() const override {return count_;}
    std::size_t memoryBytes() const override {return sizeof(*this)+cap_*sizeof(Record);}
};
