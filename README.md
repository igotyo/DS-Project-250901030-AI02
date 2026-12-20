# OTP Expiry Management System

**Institute of Space Technology (IST), Islamabad | Fall 2026**  
Course 209111: Data Structures | Instructor: Hashim Ayub  
Student: **Aliha Anwar Rana** | Registration 250901030 | Section AI02

GitHub: https://github.com/igotyo/DS-Project-250901030-AI02

## Problem and implementation

An authentication service needs to issue, verify, revoke and purge time-limited
one-time passwords at scale. This C++17 project compares the same abstract
`OtpStore` interface on three manually implemented structures:

| Structure | Representation | ID lookup | Expiry purge |
|---|---|---|---|
| Linked list | manually allocated singly linked nodes | linear | scan all nodes |
| Hash table | manually allocated power-of-two array, double hashing, tombstones, 0.7 occupied load threshold | expected constant | scan allocated slots |
| Min-heap | manually allocated array, binary tree ordered by expiry then ID | linear, intentionally unindexed | remove expired roots |

Core stores do not use STL containers. CSV loading and benchmarking use
standard-library vectors, streams, smart pointers and clocks outside the core.

Record schema: uint64 OTP ID and user ID, six-digit code (numeric internally;
input preserves leading zeros), int64 issued/expiry seconds, channel
SMS/EMAIL/APP, status ACTIVE/USED/REVOKED. TTL 30–600 seconds.

- `issue(record)`: rejects invalid fields or duplicate still-stored IDs.
- `verify(id, code, now)`: NOT_FOUND if absent, EXPIRED at expiry <= now,
  INVALID for wrong code/non-active/before issue; VALID consumes the OTP.
- `revoke(id)`: marks ACTIVE as REVOKED; repeat returns false.
- `sweep(now)`: removes every record with expiry <= now, regardless of status.
- `size()`: stored records including USED/REVOKED. `memoryBytes()`: object and
  allocated storage (excluding allocator overhead/temporary resize memory).
- Dataset generator never reuses IDs; a swept ID is no longer present, so a
  deliberate later issue using the same ID can succeed.

## Build and run

### Linux / WSL

Dependencies: GCC/g++, GNU Make, Python 3.10+, matplotlib, ReportLab.

```sh
make
make test
make allocation-test
make sanitize
python3 -m pip install matplotlib reportlab
./otp_bench
```

On restricted runners that prevent LeakSanitizer, use
`ASAN_OPTIONS=detect_leaks=0 make sanitize` and run the separate allocation test.
Full ASan/UBSan and LeakSanitizer should be run on an unrestricted Linux host.

### Windows (MSYS2 UCRT64 / MinGW-w64)

In the UCRT64 terminal, install GCC and Make if missing:
```sh
pacman -S --needed mingw-w64-ucrt-x86_64-gcc make mingw-w64-ucrt-x86_64-python
make PYTHON=python
make test
make allocation-test
./otp_bench.exe
```

Use a Python environment with matplotlib/ReportLab for charts/report; invoke
`python` rather than `python3` if needed. Windows peak memory uses PSAPI, linked
automatically. Sanitizer availability depends on compiler; use Linux/WSL for it.
Windows build is supported by the Makefile but was not executed in this Linux runner.

### CLI examples

```sh
./otp_bench --load data_scripts/samples/otps_20.csv
./otp_bench --one hash data_scripts/samples/otps_20.csv data_scripts/samples/trace_20_A.csv demo.csv
./otp_bench --interactive heap
```

Interactive commands:
```text
issue 123 7 000001 1800000000 30 APP
verify 123 000001 1800000001
verify 123 000001 1800000002
sweep 1800000030
stats
quit
```

Expected: ISSUED, VALID, INVALID, Removed 1, 0 records. Launch without flags
for the menu, choose a CSV dataset, then run a structure, export or interact.
Use `--full` for the complete benchmark after generating the datasets.

## Reproduce the experiment

```sh
python3 data_scripts/generate_otps.py
python3 benchmarks/run.py
python3 benchmarks/plot.py
python3 report/build_report.py
```

For a faster trial (writes to a different output folder):
```sh
python3 benchmarks/run.py --sizes 10000 --runs 1 --out benchmarks/quick
```

- Seed 209111; initial sizes 10,000 / 25,000 / 50,000 / 100,000.
- A login-heavy (verify/issue/revoke/sweep = 70/20/5/5%).
- B issue-heavy (20/70/5/5%); C sweep-heavy (20/10/5/65%).
- Exactly 10,000 operations for each trace; shuffled exact mix. Input files
  are regenerated deterministically and excluded from Git except small samples.
- 5 fresh sequential processes for each structure × N × workload.
- Timers use steady_clock; CSV parsing excluded. Bulk includes duplicate
  checks, mixed time includes per-operation clock and checksum bookkeeping.
- Raw CSV contains all individual timings, logical peak bytes and OS peak RSS
  in MiB. Process RSS includes inputs/runtime; logical peaks sample operation
  boundaries. Summary CSV gives medians and checks all result+size digests.
- Per-operation chart uses medians of total operation-class durations divided
  by the fixed class count, not median individual-operation latency.

## Real benchmark summary

Median mixed-operation ms (5 real runs per combination; lower is better).

| Initial N | Mix | Linked list | Hash table | Min-heap | Fastest |
|---:|:---:|---:|---:|---:|---|
| 10,000 | A | 359.25 | 64.94 | 34.55 | heap |
| 10,000 | B | 521.84 | 64.59 | 45.59 | heap |
| 10,000 | C | 412.99 | 364.37 | 8.54 | heap |
| 25,000 | A | 573.94 | 135.89 | 51.26 | heap |
| 25,000 | B | 799.27 | 146.72 | 79.88 | heap |
| 25,000 | C | 732.85 | 1729.85 | 18.51 | heap |
| 50,000 | A | 1987.33 | 443.57 | 132.09 | heap |
| 50,000 | B | 2718.21 | 271.50 | 194.35 | heap |
| 50,000 | C | 1876.51 | 3436.30 | 56.10 | heap |
| 100,000 | A | 3144.36 | 538.53 | 605.06 | hash |
| 100,000 | B | 4012.09 | 578.23 | 830.32 | hash |
| 100,000 | C | 4989.27 | 7571.89 | 251.34 | heap |

Bulk load, peak RAM and logical store memory: see [summary.csv](benchmarks/results/summary.csv).
All 180 raw trials are in [raw.csv](benchmarks/results/raw.csv), plots in benchmarks/results/.
Observed rank changes, limitations and per-workload verdict are documented in the report.

## Deliverables

- [Five-page technical report](report/OTP_Technical_Report.pdf)
- [Viva notes](docs/VIVA_NOTES.md) — line-by-line walkthrough, 15 Q&A, three modification drills.
- [Git history / push instructions](docs/PUSH_INSTRUCTIONS.md) — local branches and tag in the bundle.
- [Validation evidence](benchmarks/results/test_validation.txt) and environment details.

## AI and data declaration

ChatGPT assisted with implementation, tests, documentation, report and experiment automation. All data are synthetic and all timings are measured. This is a teaching prototype, not a production authentication service.
