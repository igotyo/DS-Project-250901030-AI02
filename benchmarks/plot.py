#!/usr/bin/env python3
"""Plot only measured medians, with one panel per workload."""
import argparse
import csv
from pathlib import Path
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

NAMES={"list":"Linked list","hash":"Hash table","heap":"Min-heap"}
COLORS={"list":"#C05046","hash":"#156C82","heap":"#8654A3"}
MIXES={"A":"A · Login-heavy","B":"B · Issue-heavy","C":"C · Sweep-heavy"}
def main():
    p=argparse.ArgumentParser()
    p.add_argument("--input",type=Path,default=Path("benchmarks/results/summary.csv"))
    p.add_argument("--out",type=Path,default=Path("benchmarks/results"))
    a=p.parse_args(); a.out.mkdir(parents=True,exist_ok=True)
    with a.input.open() as f: rows=list(csv.DictReader(f))
    plt.rcParams.update({"font.size":11,"axes.spines.top":False,"axes.spines.right":False,
                         "axes.grid":True,"grid.alpha":.23,"figure.facecolor":"white"})
    for field,label,file,log in [
        ("mixed_ms","Mixed operations (ms)","time_vs_n.png",True),
        ("bulk_ms","Bulk load (ms)","bulk_vs_n.png",True),
        ("peak_ram_mb","Process peak RAM (MiB)","memory_vs_n.png",False),
        ("logical_peak_bytes","Logical peak capacity (MiB)","logical_memory_vs_n.png",False)]:
        fig,axs=plt.subplots(1,3,figsize=(11,3.25),sharey=True,layout="constrained")
        for ax,(work,title) in zip(axs,MIXES.items()):
            for s,name in NAMES.items():
                rr=sorted((r for r in rows if r["structure"]==s and r["workload"]==work),key=lambda r:int(r["n"]))
                if not rr: continue
                y=[float(r[field])/(1048576 if field=="logical_peak_bytes" else 1) for r in rr]
                ax.plot([int(r["n"]) for r in rr],y,"o-",label=name,color=COLORS[s],lw=1.7,ms=4)
            ax.set_title(title,loc="left",fontweight="bold")
            ax.set_xlabel("Initial records (N)")
            ax.set_xticks([10000,25000,50000,100000],["10k","25k","50k","100k"])
            if log: ax.set_xscale("log"); ax.set_yscale("log"); ax.set_xticks([10000,25000,50000,100000],["10k","25k","50k","100k"])
        axs[0].set_ylabel(label); axs[0].legend(fontsize=9)
        fig.savefig(a.out/file,dpi=200,bbox_inches="tight"); plt.close(fig)
    max_n=max(int(r["n"]) for r in rows)
    fig,axs=plt.subplots(1,3,figsize=(11,3.55),sharey=True,layout="constrained")
    kinds=("issue","verify","revoke","sweep"); width=.24
    for ax,(work,title) in zip(axs,MIXES.items()):
        for j,(s,name) in enumerate(NAMES.items()):
            matches=[r for r in rows if r["structure"]==s and r["workload"]==work and int(r["n"])==max_n]
            if not matches: continue
            r=matches[0]
            y=[float(r[f"{op}_ms"])*1000/max(1,int(r[f"{op}_count"])) for op in kinds]
            ax.bar([i+(j-1)*width for i in range(4)],y,width,label=name,color=COLORS[s])
        ax.set_title(title,loc="left",fontweight="bold"); ax.set_xticks(range(4),kinds)
        ax.set_yscale("log")
    axs[0].set_ylabel("Median total / count (us/op)")
    handles,labels=axs[0].get_legend_handles_labels()
    fig.legend(handles,labels,loc="outside lower center",ncol=3,fontsize=9,frameon=False)
    fig.suptitle(f"Per-operation timings · N={max_n:,}",fontweight="bold")
    fig.savefig(a.out/"per_operation.png",dpi=200,bbox_inches="tight"); plt.close(fig)
if __name__=="__main__": main()
