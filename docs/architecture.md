# Approved baseline and next design review

MAC_X4B pairs signed 32-bit host and memory operands. A request has 1–128 pairs. Successive memory words occupy four consecutive bytes each. A host beat carries four 32-bit operands. The signed result and accumulator are 72 bits. One logical host request is active. A logical request may require multiple physical packets.

Four independent vaults initially, parameterizable in number, each target a configurable multiplier count (default four), one accumulator and an independent logical read port. Initial block size is 32 bytes and configurable. Memory latency varies. Valid/ready supports stalls. The implemented experiment is read-only; competing writes during MAC processing are excluded. The optional timing-only write service applies to the reproduction configuration. Vaults may finish out of order. RCL collects their numerical partial sums. Host and behavioral DRAM are external to the synthesizable subsystem. Throughput depends on accepted operands, memory service, reduction and feedback latency.

## Target module boundaries

| Module | Hardware counterpart and purpose |
|---|---|
| Host stimulus | External source and sink, drives operand beats and stalls output |
| Simulation clock | Models registering signals on an edge. Evaluate from one immutable state, then commit every module together |
| Memory model | External per-vault read service supplies addressed words after configurable delays |
| Operand buffer | Holds accepted operands until their matching partners and the datapath are available |
| MAC unit | Four products and one running sum per vault. Lane enables must exclude padding |
| Single vault controller | Coordinates requests, matching, issue and completion under stalls |
| RCL | Routes fragments and tracks completion to deliver one sum for the host request |
| Multiple vaults | Replicate the validated controller and exercise independent completion order |

## Post-meeting design method (9 December)

The December 30 decisions select vault-first address mapping and serial reduction for the next model. Bank scheduling and alternative reduction topologies remain outside the current baseline.

Compare useful operand pairs supplied per cycle by host and memory with the rate at which compute can accept them. Latency measures cycles to a result; initiation interval (II) measures cycles between accepted groups. Accumulator feedback can limit II even with fast multipliers. Record stalls and utilization before comparing other reduction topologies. Report useful MAC/s (one multiply plus one add counts as one MAC, or two integer operations). Throughput per area requires a documented area estimate or synthesis data. C++ alone gives neither physical area nor power. The meeting's approximate 1 ns per gate is a heuristic; component delays and clock frequency require evidence.

## Implemented single-vault read experiment

SingleVault::start supplies an aligned byte address and a word count from the test driver. SingleVault::step samples one clock edge. The controller tracks the current address and remaining words. The external memory is an immutable array plus one scripted delay per block. A pending block represents the memory port holding a response until accepted. A final partial block carries its valid word count for later pairing. The memory image must cover the whole fetched block. The word count and driver calls are software interfaces.

Hand trace for ten words starting at byte 32, eight words per block, read delays two and one:

| Edge | Read issued | Response visible | Sink accepts | Request done |
|---|---|---|---|---|
| 0 | 32 | — | — | No |
| 1 | — | — | — | No |
| 2, 3 | — | 32, eight valid words | No | No |
| 4 | — | 32, same data | Yes | No |
| 5 | 64 | — | — | No |
| 6 | — | 64, two valid words | No | No |
| 7 | — | 64, same data | Yes | Yes |
| 8 | — | — | — | No |

Completion here means the sink accepted the last memory block. In the integrated model, MAC retirement is a separate event.

SingleVault connects the separate scripted memory and controller and owns their shared cycle counter. Its clock and scripted-delay cursor advance across requests. PairingVault samples host and block availability before each edge. A group emptied on that edge can refill on the next edge. On an output stall both word positions stay fixed. The reader's finished flag denotes acceptance of the last memory block. The pairing unit's finished flag denotes acceptance of the last valid pair group. The arithmetic reference runs separately.

## Implementation checkpoint · 30 December

```text
HostGroup ------> PairingVault ------------------> accepted pairs
                       ^  |                         (test sink)
           useful data |  | buffer ready
                       |  v
                 SingleVault (clock and regression adapter)
                   ReadController <----> ScriptedMemory
```

1. SingleVault validates the complete aligned request before starting. The adapter checks backing blocks and delay coverage once. Live control uses only the two channels.
2. ReadController::evaluate presents an optional aligned byte address and response readiness. ScriptedMemory::evaluate presents request readiness and a full-block pointer when valid. A transfer requires valid and ready on the same edge. The pointer refers to memory-owned storage through evaluation. The controller adds the valid count only to the edge snapshot. It stores an address, remaining count and outstanding flag.
3. The memory commit consumes one script entry per accepted request. With delay D, the response appears at t+D and stays stable until accepted. The reader commits progress on the accepted return. Pairing uses the pre-edge buffer contents. The adapter advances the shared clock exactly once. The ten-pair pairing trace accepts host groups at 0/5/8, blocks at 2/8 and pairs at 4/7/9. Pair delivery completes at 9.

### Address calculation in isolation

For a byte address a, block size B and vault count V, let g = floor(a/B). The vault is g mod V. The local byte address is floor(g/V) × B + (a mod B). Each return to a given vault continues with its next local block. describe_range therefore records one start and count per active port. It computes metadata only. No timing, dispatch or backing-image capacity is inferred from this calculation.

Example: B=32, V=4, a=24, ten pairs. Vault 0 gets two words at local byte 24 and vault 1 gets eight at local byte 0. The other ports are empty. The test loader creates local images by dealing complete global blocks to successive ports. Each stored word identifies its global index. This independent layout checks offsets and wrap-around. The aligned regression reader still rejects an in-block start.

### Implementation sequence and verification gates

| Stage | Responsibility and evidence |
|---|---|
| 1 | scripted_memory, single_vault and pairing_vault. Preserve the aligned traces and validate the standalone channels. |
| 2 | After G1/G2, extend the read window and local pairing, then measure an always-ready consumer. Check ordering, stalls and partial blocks. |
| 3 | After G3, add timed multiplication and serial accumulation. Check overlap and signed results against the reference. |
| 4 | Connect address_mapping to descriptor dispatch, per-vault queues and the shared result path after G2/G3/G5. Check independent 1/2/4-vault progress against the global image. |
| 5 | After G1/G4, compare the abstract service and scripted service. Track response time separately from resource release. |
| 6–7 | Compare identical supply and compute workloads, then repeat regression and sanitizer checks. |

### Parameter status

IDs refer to the supplied HMC-MAC_Hyperparameters.md registry. Future sweep levels require their own approval.

| IDs | Current implementation | Pending target or deferred scope |
|---|---|---|
| P01–P03 | Four host words per beat | Packet width and physical register capacity deferred |
| P04–P06 | One full configurable block per read, 32 bytes by default | Row size unmodeled. 12/16-byte synthetic regression blocks only |
| P07–P09 | One host group, one memory block, next-edge refill | No bypass |
| P10–P13 | 1/2/4 outstanding per vault, 1/2/4 vaults, both default four. Scripted or explicit fixed delay and positive request/response spacing | No bank scheduling |
| P14–P17 | 1/2/4 multipliers (default four), serial addition, configurable positive 3/1/1 latencies, result holding | No extra output queue |
| P18–P20 | 1–128 pairs, one active request, optional timing-only write with explicit positive duration | No numerical store |
| P21–P24 | Atomic beats, per-vault FIFO (eight words by default, minimum seven), overlapping multiplication and addition | No partial beat forwarding or alternate routing |

## Integrated model · G1–G5

```text
host beat -> atomic route -> per-vault FIFO -> local host group --+
                                                                +-> matched pairs
external memory <-> read control ---------> local memory block --+       |
                                                        multipliers <---+
                                                             |
                                                    product register
                                                             |
                                                serial local accumulator
                                                             |
                                      round-robin selection of ready sums
                                                             |
                                               shared adder -> host result
```

System owns one clock. Construction begins idle at edge zero, with empty queues and round-robin priority starting at port zero. start() validates count, byte alignment, address overflow, full local backing blocks and scripted delay coverage before reserving the next edge. Each step resolves all outputs from pre-edge state. Only then does it commit, once per module. Consumers capture returned data before the memory service drops that block. Inputs must remain stable while stalled.

The adapter traverses active descriptors in ascending port order starting one edge after submission. Host beats start after the final dispatch. An earlier vault can already read. The global loader appends each word to the port selected by map_word. An entire valid beat must fit before any lane moves, even if a queue will drain. Seven FIFO words guarantee that at most three words awaiting a full group leave space for a four-word fragment. Each vault independently packs four words or its short tail. A held local group or block can refill only on an edge after it empties.

WindowMemory uses the same request and response signals as scripted regression. Supply tracks separate issue address and response offset/count. Outstanding increases on accepted issue and decreases on accepted response. Only the oldest due block may return. A full window frees a slot for the following edge. The first useful prefix can start inside the block. Matched offers stop at the shorter remaining buffer prefix or the configured lane count. Both indices advance together on transfer.

Mac computes signed 64-bit products at group acceptance and makes them eligible after M cycles. Once handed off, the first product retires after A cycles, then one every A cycles. A completed multiply waits if the accumulator still owns a group. At M=3, A=1, two full groups enter at 0 and 4, transfer at 3 and 8, and retire at 4–7 and 9–12. Local valid first appears at 13. A third group could enter at 9, so accepted-group intervals here are 4 then 5 cycles. A signed 32-bit product has magnitude at most 2^62. Every partial sum uses at most 128 terms, so its magnitude is at most 2^69. The software checks the signed 72-bit limit after each wide addition.

Each dispatched port owes exactly one return. Arbitration skips absent results and rotates after a grant. The pointer persists across requests. The selected value is held for R cycles. The next grant can occur at t+R+1. The final result is visible one edge after the last shared commit and stays valid until accepted. One active request and one-shot port ownership identify the returns. A new request can start on the next edge. Physical tags and mid-request reset are outside the software interface.

A final local commit at t optionally occupies that port for a 32-byte write on [t,t+W). New reads there can resume at t+W subject to issue spacing. No address or data is written. Another local completion requires fresh reads, which cannot enter during the prior write. System::active tracks the logical request. idle() also checks write release. Memory timing and delay cursors persist across requests. The original simulator uses a richer command scheduler.

### Measuring a cold request

hmc_bench emits one CSV row per vault. Columns before vault describe the whole request and repeat on each row. End is the last useful pair acceptance in supply mode or the final host handshake in timed mode. Elapsed is end minus submission. Divide useful pairs by elapsed cycles. The host offers continuously and accepts immediately. Write release is the last reservation expiry (zero when disabled). Drain is the later of release and end. Slash-separated edge lists record each accepted host beat, issue, response, group, handoff, local addition and shared addition. The supply sink accepts up to four pairs per vault per cycle. A narrower multiplier setting affects timed mode only.

FIFO mean and unit utilization use all sampled edges from submission through end inclusive, including inactive ports. Multiplying counts the M intervals from acceptance at t up to t+M, including the acceptance edge and excluding the due edge. Held counts completed blocked groups. Handoff edges have no active multiplication. Add active counts occupied serial cycles through retirement. Idle counts the remaining samples. Host stalls include initial dispatch. Capacity stalls split by number of destinations. Host and memory waits count empty local buffers without a fill, refill counts fill edges without output, window full requires unissued work, issue stall requires a blocked address, response stall requires held data, and MAC stall requires an unaccepted offer. Partial wait counts valid ungranted returns. Adder stalls count edges with waiting returns and a busy shared adder. Causes overlap. Each accepted beat transfers four word positions, of which only the requested count is useful. Read bytes count complete blocks and timing write bytes count 32 per event.

Storage proxies per vault are 32F bits for F queued words, 128 host bits, 8B memory bits for a B-byte block, two 64L-bit product groups for L lanes, and 72 accumulator bits reused for the held result. External service storage holds up to W full blocks plus W due times for window W. The shared path holds a 72-bit running result and 72-bit addend. Account separately for indices, descriptor counts, pending flags, round-robin position, per-port ownership, remaining completions and timers. The modeled arithmetic resources are L multipliers and one local adder per vault plus one shared adder. These estimates exclude control widths and physical layout. One MAC counts as two integer operations. There is no assumed physical clock, area or power.

These runs measure isolated requests. Sustained vector throughput requires equal total useful work and host-side partial aggregation. Paper Figure 6(a), CPU baselines and calibration remain open.

### Verified synthetic examples · 30 December

For 128 pairs, starting at byte 24, four vaults, four lanes, four outstanding per vault, FIFO eight, 32-byte blocks, read latency 13, both spacings one, M/A/R = 3/1/1, seed 20261230:

| Event | Edge |
|---|---|
| Submit and dispatch | Submit 0, ports 0–3 at 1–4 |
| Supply-only last transfer | 46 |
| Timed first and last host beats | 5 and 48 |
| Timed vault grants in port order | 71, 60, 62, 64 |
| Last shared commit and host acceptance | 72 and 73 |
| Last write release with a 30-cycle reservation | 100 |

All three modes use the same inputs. The timed response is at 73 with writes off or on. An isolated response can hide occupancy. Use the consecutive-request test to see contention. With 128 pairs at byte 28, read latency 26 and issue spacing two, timed latency was 151, 97 and 86 cycles for windows one, two and four. Supply-only times were 139, 85 and 59. The smaller final improvement with compute suggests checking serial accumulation and held groups in the traces. These measurements characterize synthetic profiles only.

## Benchmark CSV

Existing columns retain their positions. Read by name and allow appended columns. Each invocation starts at cycle zero. Group by invocation and zero-based request. Keep one row per request for all fields before vault, host_edges, rcl_edges, request through samples inclusive and sum. All other fields are per vault. Never sum repeated system fields. Empty timestamps and fill ratios mean no event or no timed groups. Slash lists contain absolute accepted edge numbers. Sum useful counts across ports, divide by common elapsed time once. For equal-width ports average utilization across all ports including inactive ones.

* Mode through write_cycles identify the workload, seed, widths, spacing and latencies. Supply always accepts up to four per vault, so use lanes=4 for matched width. With fewer lanes this compares against a wider sink. Supply has no arithmetic activity or numerical output. Timed sum is signed decimal. Validation means pair-by-pair comparison plus the independent dot product in timed mode.
* Submit is the first sampled edge. Dispatch is local descriptor acceptance. Host_first/last delimit ingress. First_pair/last_pair delimit local delivery. Last_local marks last local retirement. Partial_valid and grant separate visibility from acceptance. Final_add is the last shared retirement, result_valid the first visible output. End is output acceptance or last supply transfer. Elapsed = end − submit. Pairs_per_cycle uses useful length divided by elapsed. Samples = elapsed + 1 includes both endpoints and idle edges. All occupancy and activity fractions use samples.
* Repeats and gap describe the train. Next submit = previous end + 1 + gap. Total_pairs is cumulative. Through_response and through_drain are intervals from first submit through current end and max(end, write_release) respectively. The two cumulative rates divide total_pairs by these intervals. In supply mode the response endpoint means supply completion. Drain is the projected end if stopping there, with no drain inserted between requests. Release is a historical maximum write expiry, zero when disabled. It excludes future issue-spacing constraints. Idle means no logical work and no current write reservation.
* Host_useful excludes padding. Beats and host_edges count accepted transfers. Host_words counts four positions per beat. Host_stalls = initial_stalls (submission and dispatch) + single_stalls + split_stalls (capacity). Asymmetric_stalls is the subset of split stalls with at least one fragment fitting. Output_stalls counts valid final output without acceptance. Adder_stalls counts busy shared edges with a waiting partial. Rcl_active counts busy samples through retirement, Rcl_util divides by samples. Shared activity equals grants × R.
* Reads and responses count accepted blocks. Read_bytes includes all block positions. Memory_useful counts valid words when received. Leading_words and trailing_words partition unused response positions. Write_bytes counts 32 per reservation. Window_util is total pre-edge outstanding reads divided by window × samples. Window_full requires more reads to issue. Issue_stall requires a refused address, write_wait is its subset during write occupancy. Response_stall means downstream refusal. Host_wait and memory_wait measure empty active buffers without refill, regardless of other blockers. Packing_wait is host_wait with some FIFO words present. Refill counts fill edges with no pairs visible. FIFO high and mean sample pre-edge words. Causes overlap. Memory_wait alone cannot identify a service bottleneck.
* Groups and accepted count transfers and useful pairs, including supply groups. Mac_stall counts refused visible groups. Retired counts serial product additions. Mul_active, mul_held and mul_idle partition samples. Held is complete but blocked. Idle includes handoff. Mul_util and multiplier_stage_utilization are active / samples. Useful_lane_cycles sums actual active widths, equal to accepted × M for timed completion. Multiplier_lane_utilization divides by lanes × samples. Group_fill_efficiency divides accepted by groups × lanes for timed groups. Add_active equals retired × A. Add_idle is its complement and add_util divides active by samples. Partial_wait counts cycles with a valid ungranted local result. These are modeled events, with no physical switching interpretation.

### Progress and storage

A local queue with fewer than four words can need up to three more positions occupied before a four-word group drains. In particular a start one word into a block can leave three residual words after draining four of seven. A subsequent four-word fragment for that vault must fit before another group can drain. Six slots strand that fragment. Seven fit any fragment when fewer than four are queued. A queue blocking ingress at seven or more therefore has a group it can drain once the local consumer advances. A final short group needs only the remaining words. This argument assumes finite service, stable offers and eventual readiness. Same-edge drains give no credit.

For V vaults and L lanes, budget VL multipliers, V local adders and one shared adder. Count two 64L-bit product groups per vault (512 bits at L=4). In addition to the data estimates above allow V ownership flags, a pending count spanning 0…V, rotation spanning 0…V−1, per-vault descriptor address and count, FIFO pointers and fill, block and group indices, remaining and outstanding counts, valid bits and latency controls. Exact address, counter and timer widths await RTL decisions. External image, scripts, pending blocks, due times and diagnostic snapshots are simulator storage.
