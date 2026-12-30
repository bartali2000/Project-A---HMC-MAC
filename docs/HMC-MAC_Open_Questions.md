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
* Q12 closed for the future paper-reproduction configuration. The team approved timing-only write-back and separate measurements for response latency and memory resource release. See [the decision log](decisions.md).
* Figure 6(a): confirm the workload, measurement boundaries, Cortex-A8/NEON scope and acceptable deviation. The meeting supplied no figure-specific acceptance criterion.

## 2026-12-30 · Approved implementation contracts

The December 30 direction selects vault-first mapping and serial overlapping reduction for the baseline. Earlier alternatives remain research topics. The students approved G1–G5 together on December 30.

| Gate | Contract and test affected |
|---|---|
| G1 | Use pre-edge available slots, ordered returns, explicit read delay and request spacing, response spacing one by default. Verify full-window stalls and simultaneous issue and receive. |
| G2 | Start ingress after descriptor dispatch. Check pre-edge queue capacity. Pack four or the remaining local tail, limit whole offers by lane count. Require at least seven queue words so three buffered words can always admit another four. Verify split beats and forward progress. |
| G3 | Registered multiplier handoff and serial feedback with next-edge slot reuse. Shared adder is non-pipelined. Verify commit edges, held products and final result timing. |
| G4 | Start local write occupancy at final accumulation, release at that edge plus explicit duration, and stall new reads until release. Check independent response and drain times across requests. |
| G5 | Software start/count, streamed groups and result handshake. Use the next edge after result acceptance for a new request. Validate before mutation. Production blocks 32/64/128/256 bytes, synthetic sizes in regression only. Mid-request reset and packet encoding remain outside this model. |

### After implementation

G1–G5 are implemented and covered by local checks. Still open for paper comparison: workload and CPU/NEON scope, calibrated memory and write durations, and deviation tolerance. Hardware tag and reset conventions, physical interfaces and area evidence remain future decisions.

### 2026-12-30 · Before experiments

Cold and sequential checks now cover the current contract. Smaller FIFOs remain unsupported. Partial forwarding, different packing, overlap changes and alternate routing remain proposals requiring approval. Confirm the submitted requirements revision, Figure 6(a) workload, calibration, endpoints and tolerance before claiming reproduction. See [review](review.md).
