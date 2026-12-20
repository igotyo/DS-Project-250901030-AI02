#!/usr/bin/env python3
"""Produce five-page technical report directly from benchmark summary and plots."""
import argparse, csv
from pathlib import Path
from reportlab.lib import colors
from reportlab.lib.pagesizes import A4
from reportlab.lib.styles import ParagraphStyle
from reportlab.platypus import Paragraph, Table, TableStyle
from reportlab.pdfgen import canvas
from reportlab.lib.utils import ImageReader

ROOT=Path(__file__).resolve().parents[1]
RESULT=ROOT/"benchmarks/results"
INK=colors.HexColor("#13283D"); TEAL=colors.HexColor("#156C82")
MUTED=colors.HexColor("#47596A"); PALE=colors.HexColor("#EAF2F4")
W,H=A4; M=43; CW=W-2*M
S={
 "body":ParagraphStyle("body",fontName="Helvetica",fontSize=10.1,leading=14,textColor=INK,spaceAfter=4),
 "small":ParagraphStyle("small",fontName="Helvetica",fontSize=8.6,leading=11.5,textColor=MUTED),
 "table":ParagraphStyle("table",fontName="Helvetica",fontSize=8.3,leading=10.2,textColor=INK),
 "head":ParagraphStyle("head",fontName="Helvetica-Bold",fontSize=8.4,leading=10.4,textColor=colors.white),
}
def main():
    parser=argparse.ArgumentParser()
    parser.add_argument("--github-url",default="https://github.com/igotyo/DS-Project-250901030-AI02")
    parser.add_argument("--output",type=Path,default=ROOT/"report/OTP_Technical_Report.pdf")
    a=parser.parse_args()
    with (RESULT/"summary.csv").open() as f: rows=list(csv.DictReader(f))
    with (RESULT/"raw.csv").open() as f: raw=list(csv.DictReader(f))
    assert len(rows)==36 and len(raw)==180, "Full benchmark required"
    names={"list":"Linked list","hash":"Hash table","heap":"Min-heap"}
    mixes={"A":"Login-heavy","B":"Issue-heavy","C":"Sweep-heavy"}
    sizes=(10000,25000,50000,100000)
    def row(n,w,s): return next(r for r in rows if (int(r["n"]),r["workload"],r["structure"])==(n,w,s))
    def val(n,w,s,k): return float(row(n,w,s)[k])
    c=canvas.Canvas(str(a.output),pagesize=A4)
    c.setTitle("OTP Expiry Management System | IST 209111"); c.setAuthor("Aliha Anwar Rana")
    y=0; page=0
    def begin(label):
        nonlocal y,page
        page+=1
        c.setFillColor(TEAL); c.rect(0,H-12,W,12,fill=1,stroke=0)
        c.setFont("Helvetica-Bold",9); c.setFillColor(TEAL); c.drawString(M,H-33,"IST  /  DATA STRUCTURES 209111")
        c.setFont("Helvetica",8); c.setFillColor(MUTED); c.drawRightString(W-M,H-33,label)
        c.setStrokeColor(PALE); c.line(M,39,W-M,39)
        c.setFont("Helvetica",8); c.drawString(M,25,"Aliha Anwar Rana  |  250901030  |  AI02")
        c.drawRightString(W-M,25,f"{page} / 5")
        y=H-58
    def section(t):
        nonlocal y
        y-=9
        c.setFont("Helvetica-Bold",17); c.setFillColor(TEAL); c.drawString(M,y,t); y-=25
    def sub(t):
        nonlocal y
        y-=7
        c.setFont("Helvetica-Bold",11); c.setFillColor(INK); c.drawString(M,y,t); y-=17
    def p(t,style="body",gap=7):
        nonlocal y
        para=Paragraph(t,S[style]); _,h=para.wrap(CW,700); para.drawOn(c,M,y-h); y-=h+gap
    def table(data,widths,head=1):
        nonlocal y
        converted=[[Paragraph(str(t),S["head" if i<head else "table"]) for t in rr] for i,rr in enumerate(data)]
        t=Table(converted,colWidths=widths,hAlign="LEFT")
        t.setStyle(TableStyle([
          ("BACKGROUND",(0,0),(-1,head-1),TEAL),("VALIGN",(0,0),(-1,-1),"TOP"),
          ("ROWBACKGROUNDS",(0,head),(-1,-1),[colors.white,PALE]),
          ("LEFTPADDING",(0,0),(-1,-1),7),("RIGHTPADDING",(0,0),(-1,-1),7),
          ("TOPPADDING",(0,0),(-1,-1),4),("BOTTOMPADDING",(0,0),(-1,-1),4),
          ("LINEBELOW",(0,-1),(-1,-1),.5,TEAL)]))
        _,h=t.wrap(CW,700); t.drawOn(c,M,y-h); y-=h+10
    def img(filename,caption):
        nonlocal y
        ir=ImageReader(str(RESULT/filename)); iw,ih=ir.getSize(); h=CW*ih/iw
        c.drawImage(ir,M,y-h,CW,h,mask="auto"); y-=h+3; p(caption,"small",8)
    def end():
        assert y>=52, f"Page {page} overflows: {y}"
        c.showPage()

    begin("FALL 2026  /  TECHNICAL REPORT")
    section("1  Title and problem formulation")
    c.setFillColor(INK); c.setFont("Helvetica-Bold",29); c.drawString(M,y-12,"OTP Expiry"); c.drawString(M,y-46,"Management System")
    y-=72
    p("<b>Semester project | Institute of Space Technology, Islamabad</b><br/>"
      "Course 209111: Data Structures | Fall 2026<br/>Instructor: Hashim Ayub<br/>"
      "Student: Aliha Anwar Rana | Reg No. 250901030 | Section AI02")
    p(f'<b>GitHub repository:</b> <link href="{a.github_url}" color="#156C82">{a.github_url}</link>',"small")
    sub("Motivation and formal definition")
    p("An authentication service must place unique one-time passwords into a store, verify or revoke by ID, and remove expired records. "
      "Given a timestamp t, sweep deletes every stored record with expiry_ts <= t and returns the number removed. "
      "The store must return identical observable results under identical operations, regardless of its internal representation.")
    p("<b>Record:</b> otp_id (uint64, unique while stored), user_id (uint64), code (six digits), issued_ts, expiry_ts, channel (SMS/EMAIL/APP), status (ACTIVE/USED/REVOKED). "
      "Expiry = issued + TTL, 30-600 seconds. N = 10k, 25k, 50k, 100k; synthetic workload traces contain 10,000 operations each.")
    sub("Result contract")
    p("Verify: NOT_FOUND if absent; EXPIRED if expiry <= now; INVALID for wrong code, non-active status or time before issue; otherwise VALID and mark USED. "
      "Revoke marks only ACTIVE records. Used/revoked records remain until sweep. Duplicate issue is rejected for any still-stored ID.")
    sub("Study objective")
    p("Compare an unindexed singly linked list, double-hashed open-addressing table and binary min-heap. "
      "The heap deliberately lacks an ID index, isolating the benefit of ordering by expiry.")
    end()

    begin("THEORY AND IMPLEMENTATION")
    section("2  Theoretical complexity")
    p("n = live stored records; m = allocated array capacity; k = number removed. Cells show best / average / worst. Expected hash bounds assume uniform hashing, with resizing amortized; table and heap do not shrink.","small")
    table([
      ["Operation","Singly linked list","Double-hash table","Binary min-heap"],
      ["issue","O(1) / O(n) / O(n)","O(1) / O(1)* / O(m²)","O(1) / O(n) / O(n)"],
      ["verify / revoke","O(1) / O(n) / O(n)","O(1) / O(1) / O(m)","O(1) / O(n) / O(n)"],
      ["sweep","O(1) empty / O(n) / O(n)","O(m) / O(m) / O(m)","O(1) / O(1 + k log n) / O(n log n)"],
      ["size / memoryBytes","O(1) / O(1) / O(1)","O(1) / O(1) / O(1)","O(1) / O(1) / O(1)"],
      ["Store space","O(n), one node per record","O(m), slot array","O(m), record array"],
      ["Auxiliary per op","O(1)","O(1); O(m) rehash","O(1); O(m) grow"],
    ],[105,132,140,CW-377])
    p("*Hash issue: expected amortized constant; adversarial collisions can make rehash O(m²). "
      "Successful unique insertion is O(n) for list/heap due to duplicate scanning; heap sift-up alone is O(log n). Heap capacity m >= n. Empty sweep in a retained hash table still scans capacity.","small")
    section("3  Architecture and implementation")
    p("<b>Shared layer:</b> Record + abstract OtpStore. CSV parsers and CLI dispatch to the same virtual operations. "
      "Each store calls shared check()/markRevoked() rules; the core uses manual nodes and raw dynamic arrays, not STL containers.")
    p("<b>Linked list:</b> each node holds record and next pointer. issue scans for ID then inserts at head. Sweep uses a pointer-to-pointer to bypass expired nodes, then deletes them.")
    p("<b>Hash table:</b> power-of-two capacity, independent mixed hashes and odd stride, so every slot can be visited. "
      "EMPTY terminates lookup; TOMBSTONE preserves chains. Rehash at projected occupied load over 0.7; double capacity if active load also exceeds 0.7, otherwise clean tombstones in place-sized allocation.")
    p("<b>Heap:</b> contiguous array; parent (i-1)/2, children 2i+1 and 2i+2. Compare expiry, break ties by ID. "
      "Sift-up on append; replace root with last and sift-down on expiry removal. Status changes do not alter ordering. ID lookup stays linear.")
    p("<b>Memory and safety:</b> all owning stores disable copying and release their allocations in destructors. "
      "Tests cover duplicate/zero ID, expiry equality, revoke twice, empty sweep, tombstones/resizing and tied heap expiries. Cross-check compares results and store size after every sample operation and the full 10k C trace.")
    end()

    begin("MEASURED EXPERIMENTS")
    section("4  Experimental setup and benchmarks")
    p("<b>Environment:</b> Linux x86-64 (kernel 6.18.64), Intel Xeon Platinum 8573C, 9.7 GiB visible RAM; GCC 14.2.0, C++17, -O2 -Wall -Wextra -Wpedantic; Python 3.12.16. Virtualized environment; physical host allocation/load not controlled.")
    p("<b>Method:</b> seed 209111; exact shuffled mixes A verify/issue/revoke/sweep = 70/20/5/5%; B = 20/70/5/5%; C = 20/10/5/65%. "
      "Timestamps progress by one second per 20 operations; 5% deliberate ID misses for verify/revoke. "
      "180 fresh sequential processes (3 stores x 4 initial sizes x 3 mixes x 5 runs), steady_clock; median of five runs. CSV parsing is excluded from timings. "
      "Peak RAM uses getrusage(RUSAGE_SELF) on Linux; Windows implementation uses GetProcessMemoryInfo. Logical peak samples memoryBytes after bulk load and every operation. Fingerprints match across stores.")
    sub("Measured medians | load ms / mixed ms / peak RAM MiB")
    data=[["N / workload","Linked list","Hash table","Min-heap"]]
    for n in sizes:
      for w in mixes:
        cells=[f"{n//1000}k / {w}"]
        for s in names:
          r=row(n,w,s)
          cells.append(f'{float(r["bulk_ms"]):.2f} / {float(r["mixed_ms"]):.2f} / {float(r["peak_ram_mb"]):.2f}')
        data.append(cells)
    table(data,[82,(CW-82)/3,(CW-82)/3,(CW-82)/3])
    p("RAM is process-wide peak resident memory (including input vectors, runtime, transient allocations); 1 MiB = 1,048,576 bytes. "
      "The logical peak counts store object + allocated nodes/array at operation boundaries; allocator overhead and transient reallocations are excluded. "
      "Raw CSV and full-precision summary are in benchmarks/results/.","small")
    end()

    begin("MEASURED EXPERIMENTS  /  CONTINUED")
    sub("Mixed operation time vs N (log-log)")
    img("time_vs_n.png","Figure 1. Each point is the median of five independent trials for the same trace.")
    sub("Peak RAM vs N")
    img("memory_vs_n.png","Figure 2. Peak resident process memory (MiB), including input and runtime.")
    sub("Per-operation costs at N = 100,000")
    img("per_operation.png","Figure 3. Median total time for each operation class divided by its fixed count (microseconds per operation, log scale).")
    p("Additional plots in benchmarks/results/: bulk_vs_n.png (initial insertion time) and logical_memory_vs_n.png (allocated store capacity).","small")
    end()

    begin("INTERPRETATION")
    section("5  Comparative verdict")
    for w,mix in mixes.items():
        ranks={n:sorted(names,key=lambda s:val(n,w,s,"mixed_ms")) for n in sizes}
        sub(f"{w}  |  {mix}")
        pieces=[]
        for n,rank in ranks.items():
            best,worst=rank[0],rank[-1]
            pieces.append(f'{n//1000}k: {names[best]} {val(n,w,best,"mixed_ms"):.2f} ms / {names[worst]} {val(n,w,worst,"mixed_ms"):.2f} ms')
        p("<b>Best / worst:</b> "+"; ".join(pieces)+".")
        changes=[]
        for i,s1 in enumerate(names):
            for s2 in list(names)[i+1:]:
                for lo,hi in zip(sizes,sizes[1:]):
                    if (val(lo,w,s1,"mixed_ms")-val(lo,w,s2,"mixed_ms"))*(val(hi,w,s1,"mixed_ms")-val(hi,w,s2,"mixed_ms"))<0:
                        changes.append(f"{names[s1]} vs {names[s2]} between {lo//1000}k and {hi//1000}k")
        p("<b>Observed crossover:</b> "+("; ".join(changes)+"." if changes else "No pairwise rank reversal at sampled N = 10k, 25k, 50k, 100k.")+
          " No exact threshold can be inferred from four samples.","small",5)
        key={"A":"verify","B":"issue","C":"sweep"}[w]
        reason={
            "A":"Hash indexes IDs; list/heap scan. Hash still pays for sweeps, which can outweigh lookup gains at smaller N.",
            "B":"Unique issue scans for duplicate IDs in list/heap; hash avoids this scan, but must still sweep its capacity.",
            "C":"Heap avoids scanning untouched records on sweep; hash scans full capacity and list scans live nodes."
        }[w]
        totals=" / ".join(f"{val(100000,w,s,key+'_ms'):.2f}" for s in names)
        p(f"{reason} At 100k, {key} class totals (list / hash / heap): {totals} ms.","small",7)
    section("6  Conclusion and AI/reference declaration")
    p("Choose by workload: a hash table is naturally suited to frequent ID operations; a min-heap gives a direct expiry frontier; a linked list is simple but does not index either dimension. "
      "Measured order is specific to these traces and this machine, not a universal guarantee.")
    p("<b>Disclosure:</b> ChatGPT assisted with code, tests, synthetic generator, experimental scripts, documentation and report design. "
      "All benchmark figures are actual local runs, not AI-estimated values. The student should review and reproduce them. No external or real OTP dataset was used. "
      "Address/UB sanitizers passed with leak detection disabled (runner blocks LeakSanitizer); independent allocation-balance tests passed. Full LSan verification remains to be run on an unrestricted host.","small")
    p("<b>References/tools:</b> C++17 standard library (chrono and streams); Linux getrusage(2); Microsoft GetProcessMemoryInfo; Python random/csv/statistics; Matplotlib; ReportLab. "
      "These APIs are used for measurement/output only; the three core stores are manually implemented.","small")
    end(); c.save()
if __name__=="__main__": main()
