"""Run isolated one-request experiments. Emit CSV, including incomplete requests."""
import csv
from pathlib import Path
import re
import subprocess
import sys
import tempfile

exe = Path(sys.argv[1]).resolve(strict=True)
writer = csv.writer(sys.stdout, lineterminator="\n")
writer.writerow(("pairs", "completed", "responses", "atomics", "retries", "transaction_ns"))
for count in range(1, 129):
    with tempfile.TemporaryDirectory() as folder:
        root = Path(folder)
        (root / "graph").mkdir()
        (root / "result").mkdir()
        (root / "request.trc").write_text(f"0 0x200 MAC_X4B {count}")
        run = subprocess.run([exe, "-c", "10000", "-t", "file", "-f", "request.trc"],
                             cwd=root, text=True, capture_output=True)
        if run.returncode or "[ERROR" in run.stderr + run.stdout:
            raise RuntimeError(f"Count {count}, exit {run.returncode}: {run.stderr} {run.stdout}")
        report = (root / "result/CasHMC_no0_result.log").read_text()
        def field(label):
            match = re.search(r"^\s*" + label + r"\s*:\s*([\d.]+)", report, re.M)
            if match is None:
                raise ValueError(f"Count {count}: missing {label}")
            return match[1]
        completed = field("Transaction count")
        writer.writerow((count, completed, field("Response count"), field("Atomic count"),
                         field("Error retry count"), field("Tran latency mean") if completed == "1" else ""))
