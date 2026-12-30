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


saw_asymmetric = False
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
        first = rows[0]
        saw_asymmetric |= int(first["asymmetric_stalls"]) > 0
        shared = sum(bool(r["grant"]) for r in rows) * int(first["R"])
        if (int(first["rcl_active"]) != shared or int(first["host_useful"]) != length
                or int(first["asymmetric_stalls"]) > int(first["split_stalls"])
                or sum(int(first[k]) for k in ("initial_stalls", "single_stalls", "split_stalls"))
                != int(first["host_stalls"])):
            raise ValueError(f"System counters {args}")
        for row in rows:
            useful = int(row["accepted"])
            lanes = int(row["lanes"])
            samples = int(row["elapsed"]) + 1
            expected = useful * int(row["M"]) if mode == "timed" else 0
            if (int(row["useful_lane_cycles"]) != expected
                    or int(row["retired"]) != (useful if mode == "timed" else 0)
                    or int(row["memory_useful"]) != useful
                    or row["reads"] != row["responses"]
                    or int(row["read_bytes"]) != 4 * (useful + int(row["leading_words"]) + int(row["trailing_words"]))
                    or abs(float(row["multiplier_lane_utilization"]) - expected / (lanes * samples)) > 1e-6
                    or not 0 <= float(row["window_util"]) <= 1
                    or sum(int(row[k]) for k in ("mul_active", "mul_held", "mul_idle")) != samples):
                raise ValueError(f"Vault counters {args} {row}")


if not saw_asymmetric:
    raise ValueError("No asymmetric split stall observed")


def repeated(n, write, gap):
    args = [sys.argv[1], "timed", n, 0, 20261230, 1, 4, 4, 7, 32, 3, 1, 1, 3, 1, 1, write, 2, gap]
    output = subprocess.check_output(list(map(str, args)), text=True, timeout=30)
    a, b = csv.DictReader(output.splitlines())
    if (int(b["submit"]) != int(a["end"]) + 1 + gap or b["sum"] != a["sum"]
            or int(b["total_pairs"]) != 2 * n
            or abs(float(b["sustained_pairs_per_cycle"]) - 2*n/int(b["end"])) > 1e-6
            or abs(float(b["drained_pairs_per_cycle"]) - 2*n/int(b["drain_edge"])) > 1e-6
            or float(a["group_fill_efficiency"]) != n/4):
        raise ValueError(f"Repeated workload {args}")
    return a, b


cold, blocked = repeated(1, 30, 0)
plain, free = repeated(1, "off", 0)
full, delayed = repeated(4, 30, 40)
if (cold["end"] != plain["end"] or blocked["read_edges"] != cold["write_release"]
        or int(blocked["elapsed"]) - int(free["elapsed"]) != 24
        or int(blocked["write_wait"]) != 24 or int(delayed["write_wait"])
        or full["mul_util"] != full["multiplier_lane_utilization"]
        or float(cold["mul_util"]) <= float(cold["multiplier_lane_utilization"])):
    raise ValueError("Incorrect occupancy or lane accounting")
