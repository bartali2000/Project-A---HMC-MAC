# Open questions for Amit — Wednesday, 9 December 2026

Historical pre-meeting shortlist. The IDs below are local to that shortlist; current statuses follow it.

| Priority | ID | Decision requested |
|---|---|---|
| First | Q2 | Is scripted variable-latency block memory sufficient for single-vault acceptance? Which bank conflicts or refresh behavior must R3 demonstrate? |
| First | Q4 | How should count 128, partial host payloads and packetization relate to the paper's seven bits, MAC registers and physical payload limit? |
| First | Q5 | Which mapping and base alignment should apply for reproduction and for the four-vault subsystem? Who splits pages? |
| First | Q10 | For manuscript Fig. 6(a), is matching the HMC curve enough? Which traces, CPU baselines, address placement and error tolerance define R4? |
| First | Q11 | Should a reproduction include the source's 32-byte write-back, and how should issue-to-response latency be compared to the read-only RTL? |
| Next | Q1 | Sequential reduction or balanced tree feeding one accumulator? What area/throughput evidence should decide? |
| Next | Q6 | What latency and II should the first model expose, and how will synthesis/STA calibrate them? |
| Next | Q7 | Is one outstanding read adequate initially? Which stalls and pipeline utilization should be measured before adding overlap? |
| Next | Q8 | Must the vault hold a completed result through arbitrarily long stalls? Is a single result register adequate? |
| Later | Q9 | Distinguish pairs per request from concurrently active requests. Is additional concurrency a later experiment? |
| Optional | Q3 | Does a memory-to-memory MAC merit a separate experiment after baseline acceptance? |

Before RTL: agree on tag width, counter versus mask, aggregation, capacities, reset, address width, beat framing, invalid input and physical constraints. Before interpreting upstream sweeps: resolve count limits, unaligned segmentation, FLIT rounding and repeat-run stability documented in upstream.md.

The original external question list was unavailable for this review. For Amit: which of the current edge counts should become R3 acceptance criteria, and which should remain specific to the single-vault experiment?

## After the meeting · 9 December

The supplied final meeting list uses different IDs. Its Q10 concerns work distribution, Q11 partial results and Q12 write-back. Keep the historical IDs above for earlier references.

* Memory and mapping: external memory is sufficient; choose a basic mapping later. Define alignment, page handling and the access-dependent latency policy before extending the experiment.
* Compute, registers and buffers: D2–D4 establish the evaluation method. Physical capacity, reduction, feedback timing and useful buffering remain open. Preserve correctness under stalls.
* Requests: focus on one instruction and software decomposition. Memory-to-memory MAC and extra concurrency are optional. D5/D6 settle the preferred distribution and tracking direction. Descriptor encoding, tag lifetime and simultaneous returns need review.
* Write-back: Amit recommended modeling it. Should the reproduction model account for write queue/bank/bus occupancy while allowing the response before write completion? A functional write would need an approved destination, data and visibility contract.
* Figure 6(a): confirm the workload, measurement boundaries, Cortex-A8/NEON scope and acceptable deviation. The meeting supplied no figure-specific acceptance criterion.
