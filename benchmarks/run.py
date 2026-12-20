#!/usr/bin/env python3
"""Sequential fresh-process trials; raw rows + medians, with result fingerprint checks."""
import argparse
import csv
import statistics
import subprocess
from pathlib import Path

STRUCTURES = ("list", "hash", "heap")
METRICS = ("bulk_ms", "mixed_ms", "issue_ms", "verify_ms", "revoke_ms", "sweep_ms",
           "logical_peak_bytes", "peak_ram_mb")
COUNTS = ("issue_count", "verify_count", "revoke_count", "sweep_count")
COLUMNS = ("structure", "n", "workload", "run", *METRICS, *COUNTS, "final_size", "digest")

def main():
    p = argparse.ArgumentParser()
    p.add_argument("--exe", default="./otp_bench")
    p.add_argument("--data", type=Path, default=Path("data_scripts/generated"))
    p.add_argument("--out", type=Path, default=Path("benchmarks/results"))
    p.add_argument("--sizes", nargs="+", type=int, default=[10000,25000,50000,100000])
    p.add_argument("--runs", type=int, default=5)
    p.add_argument("--structures", nargs="+", choices=STRUCTURES, default=STRUCTURES)
    p.add_argument("--workloads", nargs="+", choices=("A","B","C"), default=("A","B","C"))
    a=p.parse_args()
    if a.runs<=0: p.error("runs must be positive")
    a.out.mkdir(parents=True, exist_ok=True)
    exe=str(Path(a.exe).resolve()); raw=[]
    with (a.out/"raw.csv").open("w", newline="") as f:
        writer=csv.DictWriter(f, fieldnames=COLUMNS); writer.writeheader()
        for n in a.sizes:
            for w in a.workloads:
                expected=None
                for structure in a.structures:
                    for run in range(1,a.runs+1):
                        cmd=[exe,"--worker",structure,str(a.data/f"otps_{n}.csv"),str(a.data/f"trace_{n}_{w}.csv")]
                        line=subprocess.check_output(cmd,text=True).strip()
                        values=next(csv.reader([line]))
                        row=dict(zip((*METRICS,*COUNTS,"final_size","digest"),values,strict=True))
                        sig=(row["digest"],row["final_size"],*(row[c] for c in COUNTS))
                        if expected is None: expected=sig
                        if sig!=expected: raise RuntimeError(f"Store mismatch: {structure} {n} {w}")
                        row.update(structure=structure,n=n,workload=w,run=run)
                        raw.append(row); writer.writerow(row); f.flush()
                    print(f"Completed {structure:4s} N={n:6d} workload={w}: {a.runs} fresh runs",flush=True)
    cols=[c for c in COLUMNS if c!="run"]
    with (a.out/"summary.csv").open("w",newline="") as f:
        writer=csv.DictWriter(f,fieldnames=cols); writer.writeheader()
        for n in a.sizes:
            for w in a.workloads:
                for s in a.structures:
                    rows=[r for r in raw if (r["n"],r["workload"],r["structure"])==(n,w,s)]
                    med={k:f"{statistics.median(float(r[k]) for r in rows):.6f}" for k in METRICS}
                    med.update({k:rows[0][k] for k in (*COUNTS,"final_size","digest")})
                    writer.writerow(dict(structure=s,n=n,workload=w,**med))
    print(f"Wrote {len(raw)} raw trials and {len(raw)//a.runs} median rows",flush=True)
if __name__=="__main__": main()
