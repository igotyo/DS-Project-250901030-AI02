#!/usr/bin/env python3
"""Deterministic, synthetic OTP records and workload traces (no real credentials)."""
import argparse
import csv
import random
from pathlib import Path

BASE = 1_800_000_000
SIZES = (10000, 25000, 50000, 100000)
MIXES = {"A": (70, 20, 5, 5), "B": (20, 70, 5, 5), "C": (20, 10, 5, 65)}
OPS = ("verify", "issue", "revoke", "sweep")
RECORD_FIELDS = ["otp_id", "user_id", "code", "issued_ts", "expiry_ts", "channel", "status"]
TRACE_FIELDS = ["op", "now"] + RECORD_FIELDS

def record(i, now, rng):
    return (i, rng.randint(1, 20000), f"{rng.randrange(1000000):06d}",
            now, now + rng.randint(30, 600), rng.choice(("SMS", "EMAIL", "APP")), "ACTIVE")

def generate(n, count, seed, out):
    rng = random.Random(seed + n)
    records = [record(i, BASE - rng.randint(0, 25), rng) for i in range(1, n + 1)]
    with (out / f"otps_{n}.csv").open("w", newline="") as f:
        w = csv.writer(f); w.writerow(RECORD_FIELDS); w.writerows(records)
    for mix, weights in MIXES.items():
        rng = random.Random(seed + n + ord(mix) * 1000000)
        # Exact proportions (for 10,000 ops), then shuffle. All stores read this same file.
        ops = [op for op, weight in zip(OPS, weights) for _ in range(count * weight // 100)]
        ops += ["verify"] * (count - len(ops))
        rng.shuffle(ops)
        known = list(records)
        with (out / f"trace_{n}_{mix}.csv").open("w", newline="") as f:
            w = csv.writer(f); w.writerow(TRACE_FIELDS)
            for t, op in enumerate(ops):
                now = BASE + t // 20
                if op == "issue":
                    r = record(len(known) + 1, now, rng); known.append(r)
                    w.writerow((op, now, *r))
                elif op == "sweep":
                    w.writerow((op, now, "", "", "", "", "", "", ""))
                else:
                    r = rng.choice(known)
                    ident = r[0] if rng.random() < .95 else 2**63 + t
                    code = r[2] if rng.random() < .9 else f"{(int(r[2])+1)%1000000:06d}"
                    w.writerow((op, now, ident, "", code, "", "", "", ""))
    print(f"Generated N={n}, {count} operations per trace")

def main():
    p = argparse.ArgumentParser()
    p.add_argument("--sizes", nargs="+", type=int, default=SIZES)
    p.add_argument("--ops", type=int, default=10000)
    p.add_argument("--seed", type=int, default=209111)
    p.add_argument("--out", type=Path, default=Path("data_scripts/generated"))
    a = p.parse_args()
    if a.ops <= 0 or any(n <= 0 for n in a.sizes): p.error("sizes and ops must be positive")
    a.out.mkdir(parents=True, exist_ok=True)
    for n in a.sizes: generate(n, a.ops, a.seed, a.out)
if __name__ == "__main__":
    main()
