# Hyperparameters · 30 December 2026

This repository view supersedes the old implementation column. It preserves the supplied alternatives and notes for research. Fixed and configurable entries describe approved implemented behavior. Deferred entries and alternatives outside those ranges need student approval. Unsupported combinations must be excluded before experiments. Physical clock, power, area, wiring and storage implementation all need RTL or physical evidence.

| ID | Current software | Original candidate levels | Research cautions |
|---|---|---|---|
| P01 host_beat_words  | Fixed four external operands per beat regardless of MAC width | 1, 2, 4, 8, 16; match block/row where feasible | Internal Host/RCL-to-vault transfer width, independent of packet payload and multiplier count. Model physical link bandwidth/serialization, not free wider wires. |
| P02 host_packet_words  | Deferred packetization | legal payload sizes; block-matched or row-matched only when legal | Distinct from beat and physical MAC register capacity. Account for headers, padding, segmentation, page/vault boundaries. |
| P03 host_register_capacity_words  | Deferred physical register file | 4, 8, 16, 32, 64, 128 (proposed) | May stream/refill. Not inferred from 7-bit count. Separate from host buffer. |
| P04 memory_block_bytes  | Configurable 32/64/128/256 bytes, default 32 | 32, 64, 128, 256 | These are HMC-MAC paper maximum block sizes; current model equates read size and block size. |
| P05 memory_read_bytes / response_beat_bytes  | Fixed full block read and response | legal access sizes, 32-byte internal chunks, full block, whole row if justified | Distinguish configured maximum block size, actual read length and transfer beat; not necessarily independent in real HMC. |
| P06 bank_row_bytes  | Deferred row model | obtain value from pinned memory configuration/spec before sweep | Whole-row fetch is a separate research variant, not necessarily a legal single HMC request. A DRAM row is not synonymous with an HMC block. |
| P07 host_buffer_capacity_words  | Fixed one group of four | one or two host beats; larger FIFO if justified | Capacity, ingress width, egress width independent. |
| P08 memory_buffer_capacity_words  | Fixed one block | one block, two blocks, segmented response buffer | Include any storage moved to memory model; cannot discard unread words. |
| P09 refill_policy  | Fixed next-edge refill | simultaneous consume/refill, ping-pong, FIFO | Current design accepts new input only if buffer empty before edge. Same-edge replacement only when prior data fully consumed or enough capacity exists. |
| P10 outstanding_reads_per_vault  | Configurable 1/2/4 in order, default 4. Legacy 1 | 1, 2, 4 | Needs request/response identity, stable responses and ordering or reassembly. |
| P11 bank_parallelism  | Deferred banks. A full window only indicates outstanding reads | serial baseline vs abstract multi-bank service; 1, 2, 4, 8, 16 bank resources if supported | Model shared data bus/return bandwidth, conflicts, service times, bank availability. 16 banks per vault is paper reference configuration, not a mandatory hardware model. |
| P12 memory_latency / memory_II  | Configurable script or fixed latency and positive issue/return spacing, uncalibrated | scripted regression plus calibrated access-dependent timing; sweep justified ranges | Separate request issue rate, response latency, transfer bandwidth and write-back occupancy. |
| P13 vault_count  | Configurable 1/2/4, default 4 | 1, 2, 4; paper-scale configuration separately if feasible | Do not silently equate paper and RTL configurations. |
| P14 multipliers_per_vault  | Configurable 1/2/4, default 4. Check both stage and useful lane utilization | 1, 2, 4 | D3; input group width need not equal multiplier count. |
| P15 reduction_topology  | Fixed serial | serial, tree, hybrid | D2; account for feedback, product storage and extra adders. |
| P16 compute_latency / II  | Configurable positive M/A/R, defaults 3/1/1. Measure issue gaps from group_edges | calibrated ranges for multiplier, reduction, accumulator and RCL | 1 ns per logic gate is only a heuristic, not clock or measured latency. |
| P17 output_buffer_depth  | Fixed result hold, no extra queue | required result holding register, optional FIFO 2/4 | Maintain valid/ready and stable result; separate correctness and optimization. |
| P18 logical_request_pairs  | Configurable 1–128 | 1, 2, 4, 8, 16, 32, 64, 128 plus all lengths for correctness | Workload input; compare equal total useful MAC count, include final host accumulation. |
| P19 host_concurrency  | Fixed one active request, cold and sequential drivers | 1 baseline; 2, 4 only optional with approval | Contexts, tags and accumulation dependencies needed. |
| P20 writeback_timing  | Configurable off or explicit occupancy per participant, uncalibrated | off vs timing-only in paper reproduction | Include occupied memory resources even after response; no numerical store. |
| P21 host_beat_acceptance_policy  | Fixed atomic, asymmetric stalls observable | atomic, partial forwarding | Atomic: accept all valid lanes only when every destination FIFO has sufficient capacity; otherwise no lane is accepted and the host retains the beat. Partial forwarding needs temporary storage, per-lane tracking and explicit handshake semantics. Compare split-beat stalls, single-destination stalls, useful throughput and storage/control cost. |
| P22 rcl_fifo_capacity_words  | Configurable ≥7, default 8. Smaller unsupported | 4, 8, 16, 32 (proposed) | Distinct from the local pairing host buffer. Verify capacity and packing permit progress for split beats and final tails; exclude unsupported parameter combinations. |
| P23 mac_overlap_policy  | Fixed overlap, two groups of 64-bit products | overlap, no overlap | One group in multiplication and one in accumulation; hold results while blocked. Additional storage is a separate future choice. |
| P24 rcl_operand_routing  | Fixed independent per-vault FIFO | per-vault FIFO, direct streaming, central buffer | Compare under equal ingress bandwidth and correct word-offset handling. |

See [measurement definitions](architecture.md) and the [review](review.md) before comparing runs.
