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
