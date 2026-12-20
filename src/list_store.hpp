#pragma once
#include "otp_store.hpp"
class ListStore final : public OtpStore {
    struct Node { Record value; Node* next; };
    Node* head_ = nullptr;
    std::size_t count_ = 0;
    Record* find(std::uint64_t id) {
        // Walk each next pointer until ID is found or the list ends.
        for (Node* p=head_; p; p=p->next)
            if (p->value.otp_id==id) return &p->value;
        return nullptr;
    }
public:
    ListStore()=default;
    ListStore(const ListStore&)=delete;
    ListStore& operator=(const ListStore&)=delete;
    ~ListStore() override {
        while (head_) { Node* old=head_; head_=head_->next; delete old; }
    }
    bool issue(const Record& r) override {
        if (!validRecord(r) || find(r.otp_id)) return false;
        head_=new Node{r,head_}; // new node points to former head
        ++count_; return true;
    }
    VerifyResult verify(std::uint64_t id,std::uint32_t code,std::int64_t now) override {
        return check(find(id),code,now);
    }
    bool revoke(std::uint64_t id) override {return markRevoked(find(id));}
    std::size_t sweep(std::int64_t now) override {
        std::size_t removed=0;
        // link points to the pointer that leads to current node (head or previous next).
        Node** link=&head_;
        while (*link) {
            Node* p=*link;
            if (p->value.expiry_ts<=now) {
                *link=p->next; delete p; ++removed; --count_; // bypass before freeing
            } else link=&p->next;
        }
        return removed;
    }
    std::size_t size() const override {return count_;}
    std::size_t memoryBytes() const override {return sizeof(*this)+count_*sizeof(Node);}
};
