# Viva notes | Aliha Anwar Rana | 250901030 | AI02

## 60-second opening
This is an OTP expiry data-structure comparison, not a real authentication server.
The three manual stores implement exactly the same abstract interface. All
receive the same seeded CSV and trace; a successful verify sets USED, revoke
sets REVOKED, and sweep physically removes records at expiry <= now.
Hashing indexes IDs, the heap orders expiry, and the list is our simple baseline.
The cost of preventing duplicate IDs is included for every structure.

## Walk through key routines (open the named header during the viva)

### Linked list: `src/list_store.hpp`
1. `Node` stores one Record and a pointer to the next Node. The head pointer is null on an empty list.
2. `find`: begin at head; `p=p->next` advances to the next node. Compare IDs; return the address of its record, not a copy. Null means not found.
3. `issue`: validate TTL/code, then scan for duplicates. Only a unique valid record may be inserted.
4. `new Node{r,head_}` allocates a node, copies the record and points its next to the old head.
5. Assign its address to head and increment count. No tail pointer is needed.
6. `sweep`: start `Node** link=&head_`; link is the address of the pointer leading to the current node.
7. Set `p=*link`. On expiry, write `*link=p->next` first, bypassing p. Then delete p and reduce count.
8. Do not advance link after deletion: it already points to the next candidate. Otherwise `link=&p->next` progresses safely.
9. Destructor repeatedly saves the old head, advances and deletes the saved pointer. Never read a freed node.

### Hash table: `src/hash_store.hpp`
1. Slot array contains a Record and EMPTY/FULL/TOMBSTONE. Capacity starts at 16 (power of two).
2. `mix` hashes sequential IDs with XOR shifts and unsigned multiplication; overflow is well-defined.
3. `start` masks the hash using cap-1; equivalent to modulo capacity for powers of two.
4. `step` mixes a different salt and forces the low bit to 1; odd stride and power-of-two capacity are coprime.
5. In find, probe p then update `p=(p+jump)&(cap_-1)`. At most cap probes.
6. EMPTY means the ID cannot appear further in that probe chain; FULL with matching ID returns its address; TOMBSTONE means keep probing.
7. In issue, first validate and search for a duplicate. A reused tombstone cannot accidentally permit a duplicate.
8. Check if projected occupied cells (FULL + tombstones + new record) exceed 70%; grow if active load exceeds 70%, otherwise rehash same-size.
9. Rehash allocates the new Slot array before replacing the member pointer. Keep old pointer and capacity.
10. Reset counts; walk old FULL entries and insert directly using new capacity and stride. Never copy old tombstones.
11. Release old array using delete[] (a single delete would be incorrect).
12. `insertKnownUnique` probes past FULL slots, reuses the first tombstone or empty slot, then increments active count.
13. Sweep scans all capacity slots, marking expired FULL slots TOMBSTONE and updating counters. Do not set EMPTY, or later colliding IDs could become unreachable.

### Heap: `src/heap_store.hpp`
1. Record array stores a complete binary tree: root at index 0; children at 2i+1, 2i+2; parent (i-1)/2.
2. Compare expiry timestamps; smaller ID breaks equal-expiry ties consistently.
3. `find` scans all occupied elements because heap order says nothing about IDs.
4. Issue checks duplicates, doubles capacity if full, writes record at count, increments count.
5. `siftUp`: while index > 0, compute parent. Stop if child is not less. Otherwise swap complete records and continue at parent.
6. Grow allocates a new array, copies occupied records, deletes old array and doubles capacity.
7. `siftDown`: while left child exists, choose the earlier-expiring child (compare right if present).
8. If child is not smaller than parent, stop; otherwise swap and descend. This repairs the path only.
9. Sweep: while root exists and root expiry <= now, decrement count, copy old last record into root, sift down.
10. If heap becomes empty, skip root assignment. If root is not expired, no other record can be expired.
11. Verify/revoke only alter status, not expiry, so no heap reorder is necessary.
12. Destructor calls delete[] on the backing array.

### Common state and benchmarking
- `check`: null -> NOT_FOUND; expiry <= now -> EXPIRED; wrong code, non-active state, or time before issue -> INVALID; otherwise mark USED -> VALID.
- `markRevoked`: only an ACTIVE record can become REVOKED. It remains stored until expiry.
- `apply` dispatches one trace operation. No store sees different workload data.
- `benchmark`: parse before timing; time bulk insertion, then trace operations; update logical peak after each operation. A rolling fingerprint includes returned values and sizes.
- Python invokes a fresh process for every trial, checks every fingerprint and computes the median of five samples.
- OS peak RSS includes parser vectors, process startup and allocation overhead; logical bytes represent the store's object and allocated nodes/array only, not allocator metadata or transient rehash memory.

## 15 viva questions and answers
1. **Why three structures?** Same API, different ordering: list is unindexed, hash indexes by ID, heap prioritizes expiry.
2. **What is the key?** Unique uint64 OTP ID; code can repeat among different IDs.
3. **Why not use std::list or unordered_map?** The assignment evaluates manual node/pointer and array/index algorithms.
4. **What is the exact expiry boundary?** expiry_ts <= now; equality counts as expired.
5. **Is successful verify repeatable?** No, it consumes the OTP by marking USED.
6. **What happens for duplicate IDs?** Reject while any record of that ID exists; after purge, the store has no historical ID registry. Generator never reuses IDs.
7. **Why double hashing?** The second hash gives a stride, reducing primary clustering versus linear probing.
8. **Why odd stride?** With capacity 2^k, an odd number is coprime to capacity, so the probe cycle covers all slots.
9. **Why tombstones?** A removed colliding key must not terminate a later key's search prematurely.
10. **Why resize at 0.7?** Keep occupied ratio bounded, maintain expected short probes; rehash also clears tombstones.
11. **Why can heap sweep stop at root?** The min-heap invariant implies the root expires first, so if it is not expired none are.
12. **Why linear verify for heap?** Expiry order does not index IDs; a separate hash index is deliberately forbidden.
13. **Why can issue be linear for list and heap?** Duplicate detection scans before insertion, even if head insert is constant or heap insertion logarithmic.
14. **Why use medians and separate processes?** Median limits outlier influence; separate processes avoid accumulated peak RSS and reused store state.
15. **Is this suitable for production authentication?** No; synthetic plaintext codes, no cryptographic randomness, throttling, persistence, locking or constant-time comparison. The purpose is DS benchmarking.

## Three live modification drills (make a temporary branch; rerun tests)
### 1. Switch double hashing to linear probing
- In HashStore::step return 1 (ignore id using (void)id). Keep start, tombstones and load threshold.
- Run make test and the sample one-store CLI. Compare time with existing double hashing.
- Expect correctness to remain, but primary clustering can worsen. Revert for final submission.

### 2. Add extend TTL
- Add virtual bool extend(id, newExpiry, now) to OtpStore, find matching record in each store.
- Reject missing/non-active/expired, expiry outside issued+30..issued+600, or non-increasing expiry.
- For list/hash assign new expiry; in heap save index before updating, then siftDown(index) because key increased.
- Add CLI command, tests (extension makes record survive old expiry but not new), and cross-check.

### 3. Turn heap into max-heap
- Reverse the comparator to earlier -> later; keep ID tie-break deterministic.
- SiftUp and siftDown still work, but sweep can no longer stop at root (latest expiry).
- Temporarily implement full scan plus remove expired item and reheapify (repair upward or downward as appropriate).
- Demonstrate why this is worse for expiry; restore min-heap and rerun all tests.

## Live demo
```sh
make
make test
make allocation-test
./otp_bench
./otp_bench --interactive heap
issue 999 12 000123 1800000000 60 APP
verify 999 000123 1800000001
verify 999 000123 1800000002
sweep 1800000060
stats
quit
```
Expected: ISSUED, VALID, INVALID, Removed 1, zero records. Explain that a
six-digit code with leading zeros is correctly preserved in input parsing.
