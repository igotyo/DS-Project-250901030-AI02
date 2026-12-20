#pragma once
#include "otp_store.hpp"
class HashStore final : public OtpStore {
    enum class SlotState : std::uint8_t { EMPTY, FULL, TOMBSTONE };
    struct Slot { Record value{}; SlotState state{SlotState::EMPTY}; };
    std::size_t cap_=16, count_=0, tombs_=0;
    Slot* slots_=new Slot[cap_];
    // Mix sequential IDs into well-distributed 64-bit hashes.
    static std::uint64_t mix(std::uint64_t x) {
        x ^= x >> 30; x *= 0xbf58476d1ce4e5b9ULL;
        x ^= x >> 27; x *= 0x94d049bb133111ebULL;
        return x ^ (x >> 31);
    }
    std::size_t start(std::uint64_t id) const {return mix(id)&(cap_-1);}
    std::size_t step(std::uint64_t id) const {
        // Odd increment is coprime to the power-of-two capacity: visits every slot.
        return (mix(id^0x9e3779b97f4a7c15ULL)&(cap_-1))|1;
    }
    Record* find(std::uint64_t id) {
        std::size_t p=start(id), jump=step(id);
        for (std::size_t i=0;i<cap_;++i,p=(p+jump)&(cap_-1)) {
            if (slots_[p].state==SlotState::EMPTY) return nullptr;
            if (slots_[p].state==SlotState::FULL && slots_[p].value.otp_id==id)
                return &slots_[p].value;
        }
        return nullptr;
    }
    void insertKnownUnique(const Record& r) {
        std::size_t p=start(r.otp_id), jump=step(r.otp_id);
        while (slots_[p].state==SlotState::FULL) p=(p+jump)&(cap_-1);
        if (slots_[p].state==SlotState::TOMBSTONE) --tombs_;
        slots_[p].value=r; slots_[p].state=SlotState::FULL; ++count_;
    }
    void rehash(std::size_t newCap) {
        Slot* fresh=new Slot[newCap]; // allocate before changing state
        Slot* old=slots_; std::size_t oldCap=cap_;
        slots_=fresh; cap_=newCap; count_=tombs_=0;
        for(std::size_t i=0;i<oldCap;++i)
            if(old[i].state==SlotState::FULL) insertKnownUnique(old[i].value);
        delete[] old;
    }
public:
    HashStore()=default;
    HashStore(const HashStore&)=delete;
    HashStore& operator=(const HashStore&)=delete;
    ~HashStore() override {delete[] slots_;}
    bool issue(const Record& r) override {
        if(!validRecord(r)||find(r.otp_id)) return false;
        // Active + tombstone occupancy controls probe lengths; purge tombstones first
        // if active occupancy itself does not require doubling.
        if((count_+tombs_+1)*10>cap_*7)
            rehash((count_+1)*10>cap_*7 ? cap_*2 : cap_);
        insertKnownUnique(r); return true;
    }
    VerifyResult verify(std::uint64_t id,std::uint32_t code,std::int64_t now) override {
        return check(find(id),code,now);
    }
    bool revoke(std::uint64_t id) override {return markRevoked(find(id));}
    std::size_t sweep(std::int64_t now) override {
        std::size_t removed=0;
        for(std::size_t i=0;i<cap_;++i) {
            Slot& s=slots_[i];
            // Do not turn into EMPTY: that would sever a collision probe path.
            if(s.state==SlotState::FULL && s.value.expiry_ts<=now) {
                s.state=SlotState::TOMBSTONE; --count_; ++tombs_; ++removed;
            }
        }
        return removed;
    }
    std::size_t size() const override {return count_;}
    std::size_t memoryBytes() const override {return sizeof(*this)+cap_*sizeof(Slot);}
    std::size_t capacity() const {return cap_;}
    std::size_t tombstones() const {return tombs_;}
};
