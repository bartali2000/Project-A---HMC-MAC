# Decision log — 2026-12-07

Approved by the session brief: the baseline recorded in architecture.md. The original simulator has its own experimental configuration. No new hardware parameters approved.

Software choices for this milestone: C++17/CMake, Clang/GCC signed __int128 with a configure probe, exact signed decimal output, std::invalid_argument for unequal lengths, zero pairs and more than 128 pairs. These choices apply to the software reference only. Standard C++17 does not require __int128. Targets without it need a separately verified wide implementation.

Proposal for verification discussion: encode a result as 18 hexadecimal digits, most significant nibble first, representing the residue modulo 2^72. Zero is 000000000000000000 and minus one is FFFFFFFFFFFFFFFFFF. Convenient for $readmemh and bitwise comparison. Signed decimal is easier to inspect but needs signed conversion on import. Word order and framing for a binary transport are open. No RTL vector interface adopted.

Approved follow-up: the first single-vault memory experiment issues one aligned 32-byte read at a time. Tests supply a positive delay for each read. Each tick samples one edge. A read issued at edge t with delay D becomes available at edge t+D. The reader accepts the next block on a separate edge after the preceding response transfers. These rules define the experiment; bank mapping, datapath timing and RTL protocols remain open.

Single-vault pairing experiment: use one buffered memory block and one four-word host group. The software driver uses the logical request length to infer the useful words in the last group. Each step presents the available matched prefix from the current group and block; stalls preserve it. This is an experimental interface. RTL lane encoding, MAC service time and sustained throughput remain open.

## 2026-12-09 · Post-meeting team decisions

Source: HMC-MAC_Meeting_2026-12-09.md and HMC-MAC_Requirements_Addendum.md supplied by the students. Amit recommended balancing operand supply and compute, an external variable-latency memory model, and investigation of write-back. Alon and Bar approved the following future design directions.

| ID | Approved direction | Still to determine |
|---|---|---|
| D1 | Keep scripted memory as a regression reference. Later separate its behavior from vault control and evaluate an access-dependent external model. | Access patterns and delay parameters. Full DRAM scheduling is outside the baseline. |
| D2 | Select reduction topology after measuring operand supply, feedback and compute service. | Tree, serial or hybrid implementation and stage timing. |
| D3 | Parameterize future multiplier count per vault; default four. Compare one, two and four on identical workloads. | Utilization and area trade-off. Host group width stays four. |
| D4 | Four host operands per beat; 1–128 pairs per logical request. | Physical register capacity, refill rate, packet payload and encoding. |
| D5 | RCL distributes work by vault. Each assigned vault manages its local blocks and returns one accumulated partial sum per request. This division of work is a team choice. | Descriptors for noncontiguous blocks, page splitting and interface. |
| D6 | Prefer a completion counter and operand indices. Count distinct accepted responses, including multiple simultaneous returns. Retain request identity and referenced operands through final consumption. | Duplicate prevention, underflow guards and minimum metadata; review new choices before implementation. |

Team milestones for 2027: software model Jan 2; reproduction/analysis and midterm Jan 20; RTL, verification and performance Feb 13; synthesis, physical design, GDSII and report draft Mar 27; early completion Apr 17; official deadline May 23. Midterm and final dates were reported as fixed. Single-vault development and scaling are subtasks of the software milestone. The working addendum does not establish approval of the full submitted specification.

## 2026-12-09 · Approved future write-back semantics

For paper reproduction, model the time and memory resources consumed by write-back. The MAC response may be generated before the write completes, consistent with the pinned upstream simulator. Measure response latency separately from the time at which memory resources become available again. Model contention through resource occupancy. Do not write numerical values to memory or add a fixed delay to every MAC response.

The next development step after studying the existing implementation is to separate the external memory model from the vault controller. Preserve the existing cycle traces and functional behavior. Implementation requires the students’ approval of the exact interface.

## 2026-12-30 · Approved software model direction

The team's implementation brief and design review supersede the earlier open topology and mapping choices. These are target contracts. See architecture.md for verified implementation status.

* Use one simulation clock. Evaluate signals from current state, resolve ready/valid transfers, then commit updates. Preserve the aligned scripted single-read experiment. External memory owns read timing and full-block responses. The controller supplies useful ranges. The next model supports one, two or four reads outstanding per vault (default four), ordered responses and at most one transfer per channel per cycle.
* Map consecutive global blocks across vaults in round-robin order. Accept word-aligned byte addresses. Dispatch one descriptor per participating vault, at most one per edge. A four-word host beat enters all destination queues atomically or waits intact. Each queue defaults to eight words. The separate local host group and one-block pairing buffers retain next-edge refill.
* Support one, two or four vaults and multipliers per vault, default four each. For each accepted group, overlap parallel signed multiplication with serial addition of the preceding group. Allow one group in multiplication and one in accumulation. Hold completed products until handoff. Use signed 64-bit products and signed 72-bit sums. Starting simulation latencies are 3 cycles for multiplication, 1 for local addition and 1 for shared addition.
* Arbitrate distinct participating vault results round-robin into a shared accumulator. Count accepted results separately from retired additions. Hold output through stalls. Keep one active logical request. Functional mode disables write-back. The reproduction option accounts for one timing-only 32-byte write per participating vault, without changing stored words.
* Compare always-ready supply with timed compute on matched inputs. Report event cycles, useful work, stalls, utilization, traffic and resource estimates. Require separate evidence for physical timing and area.

### 2026-12-30 · G1–G5 approved by the team

G1 uses pre-edge credits, ordered returns and explicit service parameters. G2 waits for descriptor dispatch before ingress, tests pre-edge space, requires seven or more FIFO words and packs four or the local tail. Pair delivery accepts the whole visible prefix up to the lane limit. G3 uses registered stage boundaries, serial feedback and a non-pipelined shared adder. G4 starts local write occupancy at the last addition and releases at that edge plus the explicit duration. G5 uses software submission, streamed beats, next-edge restart after result transfer and 32/64/128/256-byte production blocks. See the [gate table](HMC-MAC_Open_Questions.md) for the tests.

### 2026-12-30 · Verification note

G1–G5 remain unchanged. Repeated submissions use the existing lifecycle. Lane, stage and asymmetric blocking counters are observations only. The [registry](HMC-MAC_Hyperparameters.md) separates implemented settings from research alternatives.
