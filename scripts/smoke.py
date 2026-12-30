"""Matched cold-start supply and compute runs. Write CSV to stdout."""
import csv
import subprocess
import sys


def workloads():
    for length in (1, 4, 8, 16, 32, 64, 128):
        for address in (0, 24):
            yield length, address, 4, 4, 4, 8, 32, 13, 1, 1, 3, 1, 1
    for vaults in (1, 2, 4):
        for lanes in (1, 2, 4):
            for window in (1, 2, 4):
                yield 128, 28, vaults, lanes, window, 8, 32, 26, 2, 1, 3, 1, 1
    yield 128, 60, 2, 2, 2, 16, 64, 36, 4, 2, 5, 2, 3


header = None
for length, address, *config in workloads():
    for mode, write in (("supply", []), ("timed", []), ("timed", [30])):
        args = [sys.argv[1], mode, length, address, 20261230, *config, *write]
        output = subprocess.run(list(map(str, args)), text=True, stdout=subprocess.PIPE,
                                check=True, timeout=30).stdout.splitlines()
        if len(output) != config[0] + 1:
            raise ValueError(f"Missing vault rows for {args}")
        if header is None:
            header = output[0]
            print(header)
        if header != output[0]:
            raise ValueError(f"CSV header changed for {args}")
        rows = list(csv.DictReader(output))
        if sum(int(row["accepted"]) for row in rows) != length:
            raise ValueError(f"Incorrect pair count for {args}")
        for row in rows:
            groups = len(row["group_edges"].split("/")) if row["group_edges"] else 0
            active = groups * int(row["M"]) if mode == "timed" else 0
            if int(row["mul_active"]) != active or int(row["add_active"]) != int(row["retired"]) * int(row["A"]):
                raise ValueError(f"Incorrect active cycles for {args}, vault {row['vault']}")
        print(*output[1:], sep="\n")
