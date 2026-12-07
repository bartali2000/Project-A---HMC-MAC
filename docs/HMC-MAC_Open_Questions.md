# Open questions for Amit — Wednesday, 9 December 2026

All entries are open. No supervisor approvals are recorded.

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
