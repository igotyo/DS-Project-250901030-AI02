# Reproduce report
Run the full benchmark, then `python3 benchmarks/plot.py`, followed by
`python3 report/build_report.py`. The report reads measured summary rows, not
manually assigned timings. It uses ReportLab. Supply --github-url when a
real public or private repository URL is known.
