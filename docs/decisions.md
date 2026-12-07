# Decision log — 2026-12-07

Approved by the session brief: the baseline recorded in architecture.md. The original simulator has its own experimental configuration. No new hardware parameters approved.

Software choices for this milestone: C++17/CMake, Clang/GCC signed __int128 with a configure probe, exact signed decimal output, std::invalid_argument for unequal lengths, zero pairs and more than 128 pairs. These choices apply to the software reference only. Standard C++17 does not require __int128. Targets without it need a separately verified wide implementation.

Proposal for verification discussion: encode a result as 18 hexadecimal digits, most significant nibble first, representing the residue modulo 2^72. Zero is 000000000000000000 and minus one is FFFFFFFFFFFFFFFFFF. Convenient for $readmemh and bitwise comparison. Signed decimal is easier to inspect but needs signed conversion on import. Word order and framing for a binary transport are open. No RTL vector interface adopted.

Approved follow-up: the first single-vault memory experiment issues one aligned 32-byte read at a time. Tests supply a positive delay for each read. Each tick samples one edge. A read issued at edge t with delay D becomes available at edge t+D. The reader accepts the next block on a separate edge after the preceding response transfers. These rules define the experiment; bank mapping, datapath timing and RTL protocols remain open.

Single-vault pairing experiment: use one buffered memory block and one four-word host group. The software driver uses the logical request length to infer the useful words in the last group. Each step presents the available matched prefix from the current group and block; stalls preserve it. This is an experimental interface. RTL lane encoding, MAC service time and sustained throughput remain open.
