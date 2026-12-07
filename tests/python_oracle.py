"""Compare the C++ reference with independent Python integer expectations."""
import random
import subprocess
import sys

rng = random.Random(20261207)
low, high = -(2**31), 2**31 - 1
cases = [[(a, b)] * 128 for a in (low, high) for b in (low, high)]
for length in range(1, 129):
    for repeat in range(4):
        cases.append([(rng.randint(low, high), rng.randint(low, high))
                      for _ in range(length)])

rows = [f"{len(pairs)} " + " ".join(f"{a} {b}" for a, b in pairs)
        for pairs in cases]
result = subprocess.run([sys.argv[1], "--batch"], input="\n".join(rows),
                        text=True, capture_output=True, check=True)
actual = result.stdout.splitlines()
if len(actual) != len(cases):
    raise RuntimeError(f"Expected {len(cases)} responses, received {len(actual)}")
for index, pairs in enumerate(cases):
    expected = str(sum(a * b for a, b in pairs))
    if actual[index] != expected:
        raise ValueError(f"Case {index}, seed 20261207: {actual[index]} != {expected}")
print(f"{len(cases)} independent expectations matched")
