# OTP Expiry Management System

## Student Information
- Name: Aliha Anwar Rana
- Registration No: 250901030
- Section: AI02
- Course: Data Structures (209111)
- Instructor: Sir Hashim Ayub
- Institute of Space Technology

## Project Description

This project manages one-time passwords (OTPs) by issuing, verifying,
revoking and removing expired OTPs. It compares three data structures
under identical workloads.

## Data Structures Used

1. Singly Linked List
2. Hash Table using Double Hashing
3. Binary Min-Heap

All three data structures are implemented manually in C++.

## Features

- Issue and verify OTPs
- Prevent OTP reuse
- Revoke OTPs
- Remove expired OTPs
- Load CSV datasets
- Compare execution time and memory consumption
- Export benchmark results

## How to Run

Compile:
```powershell
g++ -std=c++17 -O2 -Wall -Wextra src/main.cpp -o otp_bench.exe -lpsapi
```

Run:
```powershell
.\otp_bench.exe
```

## Benchmark Summary

Measured median mixed-operation time in milliseconds at N = 100,000,
from the earlier beginner-edition Linux benchmark runs:

| Workload | Linked List | Hash Table | Min-Heap |
|---|---:|---:|---:|
| Login-heavy | 1730.72 | 232.45 | 272.37 |
| Issue-heavy | 1958.56 | 206.96 | 304.34 |
| Sweep-heavy | 2294.69 | 2698.09 | 110.27 |

The hash table performs best for frequent ID operations, while
the min-heap performs best for expired OTP removal.

Python scripts are included for reproducing datasets, benchmarks and graphs.
Python is not required for the interactive C++ demonstration.

## AI Declaration

ChatGPT assisted with implementation, simplification, testing and documentation.
