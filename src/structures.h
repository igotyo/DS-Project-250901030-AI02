#pragma once
#include <cstdint>
#include <cstddef>

using namespace std;

// Short names for the original record types.
using ID = uint64_t;
using Time = int64_t;
using Code = uint32_t;
enum class Channel : uint8_t { SMS, EMAIL, APP };
enum class Status : uint8_t { ACTIVE, USED, REVOKED };
enum class Result { VALID, INVALID, EXPIRED, NOT_FOUND };

struct Record {
    ID otp_id, user_id;
    Code code;
    Time issued_ts, expiry_ts;
    Channel channel;
    Status status;
};

// All three classes use these same rules.
class OtpStore {
protected:
    virtual Record* find(ID id) = 0;
    bool valid(const Record& r) {
        return r.code <= 999999 && r.issued_ts >= 0 &&
               r.expiry_ts >= r.issued_ts &&
               r.expiry_ts - r.issued_ts >= 30 &&
               r.expiry_ts - r.issued_ts <= 600 &&
               static_cast<unsigned>(r.channel) <= 2 &&
               static_cast<unsigned>(r.status) <= 2;
    }
public:
    OtpStore() = default;
    OtpStore(const OtpStore&) = delete; // prevent copying owning pointers
    OtpStore& operator=(const OtpStore&) = delete;
    virtual ~OtpStore() = default;
    virtual bool issue(const Record& r) = 0;
    virtual size_t sweep(Time now) = 0;
    virtual size_t size() const = 0;
    virtual size_t memoryBytes() const = 0;

    Result verify(ID id, Code code, Time now) {
        Record* r = find(id);
        if (r == nullptr) return Result::NOT_FOUND;
        if (now >= r->expiry_ts) return Result::EXPIRED;
        if (r->code != code || r->status != Status::ACTIVE || now < r->issued_ts)
            return Result::INVALID;
        r->status = Status::USED;
        return Result::VALID;
    }
    bool revoke(ID id) {
        Record* r = find(id);
        if (r == nullptr || r->status != Status::ACTIVE) return false;
        r->status = Status::REVOKED;
        return true;
    }
};

// 1. SINGLY LINKED LIST
class ListStore : public OtpStore {
    struct Node {
        Record record;
        Node* next;
    };
    Node* head = nullptr;
    size_t count = 0;

    Record* find(ID id) override {
        Node* p = head;
        while (p != nullptr) {
            if (p->record.otp_id == id) return &p->record;
            p = p->next;
        }
        return nullptr;
    }
public:
    bool issue(const Record& r) override {
        if (!valid(r) || find(r.otp_id) != nullptr) return false;
        head = new Node{r, head}; // new node points to the old first node
        count++;
        return true;
    }
    size_t sweep(Time now) override {
        Node* current = head;
        Node* previous = nullptr;
        size_t removed = 0;
        while (current != nullptr) {
            if (current->record.expiry_ts <= now) {
                Node* old = current;
                current = current->next;
                if (previous == nullptr) head = current;
                else previous->next = current;
                delete old;
                count--;
                removed++;
            } else {
                previous = current;
                current = current->next;
            }
        }
        return removed;
    }
    size_t size() const override { return count; }
    size_t memoryBytes() const override { return sizeof(*this) + count * sizeof(Node); }
    ~ListStore() override {
        // Delete every remaining node, even if its OTP has not expired.
        while (head != nullptr) {
            Node* old = head;
            head = head->next;
            delete old;
        }
    }
};

// 2. OPEN-ADDRESSING HASH TABLE
class HashStore : public OtpStore {
    enum State { EMPTY, FULL, DELETED };
    struct Slot { Record record{}; State state = EMPTY; };
    size_t cap = 16, count = 0, deleted = 0;
    Slot* table = new Slot[cap];

    size_t first(ID id) const { return id % cap; }
    // A different divisor gives an odd jump; odd jumps reach all slots.
    size_t jump(ID id) const { return 1 + 2 * (id % (cap / 2 - 1)); }

    Record* find(ID id) override {
        size_t pos = first(id);
        for (size_t i = 0; i < cap; i++) {
            if (table[pos].state == EMPTY) return nullptr;
            if (table[pos].state == FULL && table[pos].record.otp_id == id)
                return &table[pos].record;
            pos = (pos + jump(id)) % cap;
        }
        return nullptr;
    }
    // Called only when we already know the ID is unique.
    void insert(const Record& r) {
        size_t pos = first(r.otp_id);
        while (table[pos].state == FULL)
            pos = (pos + jump(r.otp_id)) % cap;
        if (table[pos].state == DELETED) deleted--;
        table[pos] = {r, FULL};
        count++;
    }
    void resize(size_t newCap) {
        Slot* old = table;
        size_t oldCap = cap;
        table = new Slot[newCap];
        cap = newCap;
        count = deleted = 0;
        for (size_t i = 0; i < oldCap; i++)
            if (old[i].state == FULL) insert(old[i].record);
        delete[] old;
    }
public:
    bool issue(const Record& r) override {
        if (!valid(r) || find(r.otp_id) != nullptr) return false;
        // Keep projected occupied load at or below 70%.
        if ((count + deleted + 1) * 10 > cap * 7) {
            if ((count + 1) * 10 > cap * 7) resize(cap * 2);
            else resize(cap); // clear tombstones without growing
        }
        insert(r);
        return true;
    }
    size_t sweep(Time now) override {
        size_t removed = 0;
        for (size_t i = 0; i < cap; i++) {
            if (table[i].state == FULL && table[i].record.expiry_ts <= now) {
                table[i].state = DELETED; // don't break the probe sequence
                count--;
                deleted++;
                removed++;
            }
        }
        return removed;
    }
    size_t size() const override { return count; }
    size_t memoryBytes() const override { return sizeof(*this) + cap * sizeof(Slot); }
    size_t capacity() const { return cap; }
    size_t tombstones() const { return deleted; }
    ~HashStore() override { delete[] table; }
};

// 3. BINARY MIN-HEAP (array, earliest expiry at index 0)
class HeapStore : public OtpStore {
    size_t cap = 16, count = 0;
    Record* heap = new Record[cap];

    Record* find(ID id) override {
        // Heap order is by expiry, not ID; search linearly on purpose.
        for (size_t i = 0; i < count; i++)
            if (heap[i].otp_id == id) return &heap[i];
        return nullptr;
    }
    void swapRecords(size_t a, size_t b) {
        Record temp = heap[a];
        heap[a] = heap[b];
        heap[b] = temp;
    }
    bool earlier(size_t a, size_t b) {
        // Equal expiries can appear in either order.
        return heap[a].expiry_ts < heap[b].expiry_ts;
    }
    void grow() {
        Record* bigger = new Record[cap * 2];
        for (size_t i = 0; i < count; i++) bigger[i] = heap[i];
        delete[] heap;
        heap = bigger;
        cap *= 2;
    }
    void siftUp(size_t i) {
        while (i > 0) {
            size_t parent = (i - 1) / 2;
            if (!earlier(i, parent)) break;
            swapRecords(i, parent);
            i = parent;
        }
    }
    void siftDown(size_t i) {
        while (2 * i + 1 < count) {
            size_t child = 2 * i + 1;
            size_t right = child + 1;
            if (right < count && earlier(right, child)) child = right;
            if (!earlier(child, i)) break;
            swapRecords(i, child);
            i = child;
        }
    }
public:
    bool issue(const Record& r) override {
        if (!valid(r) || find(r.otp_id) != nullptr) return false;
        if (count == cap) grow();
        heap[count] = r;
        count++;
        siftUp(count - 1);
        return true;
    }
    size_t sweep(Time now) override {
        size_t removed = 0;
        while (count > 0 && heap[0].expiry_ts <= now) {
            count--;
            removed++;
            if (count > 0) {
                heap[0] = heap[count];
                siftDown(0);
            }
        }
        return removed;
    }
    size_t size() const override { return count; }
    size_t memoryBytes() const override { return sizeof(*this) + cap * sizeof(Record); }
    ~HeapStore() override { delete[] heap; }
};
