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
        try:
            run = subprocess.run([exe, "-c", "10000", "-t", "file", "-f", "request.trc"],
                                 cwd=root, text=True, capture_output=True, timeout=60)
        except subprocess.TimeoutExpired as error:
            raise RuntimeError(f"Count {count} timed out: {error.stdout!r} {error.stderr!r}") from error
        if run.returncode or "[ERROR" in run.stderr + run.stdout:
            raise RuntimeError(f"Count {count}, exit {run.returncode}: {run.stderr} {run.stdout}")
        path = root / "result/CasHMC_no0_result.log"
        if not path.is_file():
            raise ValueError(f"Count {count}: missing result log. {run.stdout} {run.stderr}")
        report = path.read_text()

        def field(label, pattern=r"\d+"):
            match = re.search(r"^[ \t]*" + label + r"[ \t]*:[ \t]*(" + pattern + r")[ \t]*$",
                              report, re.M)
            if match is None:
                raise ValueError(f"Count {count}: missing or invalid {label}. Log:\n{report}")
            return match[1]

        completed = field("Transaction count")
        responses = field("Response count")
        atomics = field("Atomic count")
        if completed not in ("0", "1") or (completed == "1" and (responses, atomics) != ("1", "1")):
            raise ValueError(f"Count {count}: inconsistent one-request results. Log:\n{report}")
        latency = field("Tran latency mean", r"\d+(?:\.\d+)? ns").split()[0] if completed == "1" else ""
        writer.writerow((count, completed, responses, atomics, field("Error retry count"), latency))
