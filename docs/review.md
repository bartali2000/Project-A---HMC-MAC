# Software stabilization report · 30 December 2026

## A. Executive summary

The baseline passed its tests. It lacked a permanent historical comparison, per-lane accounting and sustained measurements. The new checks found no change in legal integrated outputs or legacy timing. The model is ready for controlled synthetic experiments within the approved settings. This does not establish physical performance or reproduction of published results.

Started clean on dev/initial-reference at 9631178412ee64e2c17c5f211d8d34f4395e9a1b. No difference from the review target. Upstream remained at 35174c803dc9053957c277cbf5e62e5c00859aa3. The supplied December decisions and subsequent G1–G5 approvals govern this review. The available final1.docx matches the preliminary snapshot byte for byte. The actual later submitted revision was unavailable. Paper observations use the available manuscript text extraction.

## B. Findings

| Finding | Severity | File/function | Root cause and example | Resolution | Verification |
|---|---|---|---|---|---|
| Retained response could dangle | Medium, standalone inspection | Supply::evaluate | Copying ReadOutputs copied a borrowed pointer. Popping a response before inspecting the saved edge invalidated it. Integrated order already copied in time. | Own visible words in the snapshot. Live memory wires remain borrowed until commit. | boundary_cases commits memory first and reads 42 afterward |
| Local address wrap | Medium, standalone only | Supply::start | Two words starting at SIZE_MAX−3 passed alignment and could issue the next block at zero. System already rejected this. | Reject before updating state | boundary_cases |
| Malformed input could stall or index past a block | Medium, standalone only | Supply::evaluate | Zero width never progressed. Short response with a large offset could underflow the available count. | Reject zero or >4 width and wrong block length | boundary_cases |
| Out-of-contract wide arithmetic | Low defensive risk | checked_sum | Adding maximal signed 128-bit input and one before checking could overflow. Legal products cannot reach this. | Check operands before adding | boundary_cases and sanitizer |
| Incomplete measurement | Research risk | benchmark sample and main | A single useful lane counted like four for stage activity. Split stalls lacked fragment detail. Cold runs hid continuing writes. | Keep the valid stage counter and add lane, fragment and train counters | metrics and saved example |
| Verification portability | Low | CMake and tests | Temporary trace depended on a local workspace | Compile exact historical files in a temporary directory | legacy_compare |

None required changing an approved decision. No evidence of numerical corruption in legal integrated requests. The new assertions detect bookkeeping faults in Release. A future split of System would make separate RCL testing easier but would add interface and ordering decisions. Keep the existing boundaries pending a concrete need.

## C. Changes and study guide

* model/supply.hpp and model/supply.cpp own snapshot data, count useful response words and check transfer bounds and conservation. Code inspecting SupplyEdge.outputs.response now sees an optional value instead of a pointer. Boolean and arrow access still work.
* model/mac.cpp checks arithmetic inputs and outstanding product counts. model/system.hpp and model/system.cpp carry useful words and asymmetric stalls and validate queue, ownership and completion counts.
* scripts/benchmark.cpp appends metrics and accepts repeated submissions. scripts/smoke.py validates counters and repeated examples. results/sequential.csv preserves the second README train command.
* CMakeLists.txt enables warnings and three new tests. tests/legacy_trace.cpp generates the original trace. tests/legacy_compare.py builds the old code safely. tests/integrated_batch.cpp directs the existing Python oracle into System. tests/test_cycle_model.cpp adds boundary checks, independent writes, held payloads and randomized cases.
* README.md gives commands. docs/architecture.md defines metrics and storage. docs/HMC-MAC_Hyperparameters.md tracks P01–P24. docs/decisions.md and docs/HMC-MAC_Open_Questions.md distinguish evidence from proposals. This report is docs/review.md. changes.md records the work.

### Follow one request

1. **Legacy reader.** In scripted_memory.hpp/.cpp, image and delays belong to the service. reads_issued_ advances on an accepted address. pending_ owns a full block until handshake. wait_edges_ controls visibility. In single_vault.hpp/.cpp, ReadController owns address_, remaining_words_ and outstanding_. A valid address meeting ready reserves the only slot. An accepted response advances the address or finishes. SingleVault copies visible data into VaultEdge before commit. In pairing_vault.hpp/.cpp, host_ and block_ are independent registers. Both indices advance only on accepted pairs. Reader completion can precede the last pair. No defect found within the aligned contract.
2. **Integrated supply.** In supply.cpp, WindowMemory owns a queue of data with due edges. Only its head can return. cursor_ consumes one delay per accepted read. next_issue_, next_return_ and write_release_ persist. Supply owns issue_address_, blocks_left_ and outstanding_. On a two-slot trace, issue at 0 and 1, receive at 5, issue again at 6. A simultaneous issue and receive below capacity leaves credit unchanged. A newly received block is unavailable for pairing until the next edge. receive_offset_ skips the initial prefix once. unpacked_ and words_to_receive_ count words outside the local buffers. remaining_ includes buffered work. Transfer only the common prefix within sink width.
3. **Routing.** address_mapping.hpp/.cpp distributes whole blocks round-robin while retaining byte offset. Integer division by vault count removes the vault digit. describe_range coalesces revisits into one continuous local descriptor. At byte 24 with ten pairs and 32-byte blocks, port 0 gets two and port 1 gets eight. The independent test deals blocks into local arrays. No mapping discrepancy found.
4. **MAC.** In mac.hpp/.cpp multiplying_ holds signed 64-bit products until multiply_due_. products_ feeds one serial addition at a time via index_ and add_due_. to_issue_ counts unaccepted pairs and to_add_ counts unretired products. sum_ resets on start. valid_ holds the final result. Accepted groups at 0 and 4 hand off at 3 and 8. Retirements at 4–7 and 9–12 yield valid at 13. Edge 7 holds the second group despite simultaneous final retirement of the first. Use actual acceptance gaps for initiation intervals.
5. **System and RCL.** system.hpp/.cpp owns descriptors_, each port FIFO and sent_. Dispatch one participant per edge. evaluate_host checks all fragments against old capacity. A rejected offer changes no ingress index, even if local packing drains words. delivered_ tracks accepted pairs. owes_result and pending_ prevent duplicate grants. rotation_ advances after each grant across requests. commit_return captures addend_ and reserves the shared adder until add_due_. Zero pending can coexist with a busy adder. Only the last commit sets result_valid_ for the following edge. Output holds until accepted.
6. **Clock.** System::step samples old state, resolves handshakes, then commits. Ready and valid together transfer data. Per-port evaluation reads only local state and shared immutable settings. Arbitration runs after all evaluations. Enqueue follows drain using the already fixed capacity decision. Only step advances the global clock. Inactive steps advance time too. Independence follows from inspection and simultaneous-event tests. No separate reversed-order simulator was run.
7. **Verification.** reference/arithmetic_reference.hpp/.cpp widens before multiplying and formats signed extrema safely. tests/test_arithmetic_reference.cpp and tests/python_oracle.py cover independent sums. tests/test_single_vault.cpp and tests/test_operand_pairing.cpp check stalls and tails. tests/test_address_mapping.cpp checks independent block distribution. tests/test_cycle_model.cpp compares original image slices, partial ownership and event order. scripts/upstream_sweep.py checks upstream completion logs separately and is outside CTest.
8. **Measurement.** Start with one row in [the saved train](../results/sequential.csv). Follow read_edges, response_edges, group_edges, handoff_edges, add_edges and rcl_edges. Use the [schema](architecture.md#benchmark-csv) to combine ports. A gap between supply and timed rates alone cannot isolate a reduction bottleneck.

## D. Verification results

Apple Clang 21.0.0 arm64, CMake and CTest 3.31.3, shell Python 3.15.2 and CMake-selected Python 3.9.23. Fresh directories for each configuration and phase.

| Build | Before passed / failed | Final passed / failed |
|---|---|---|
| Debug | 6 / 0 | 9 / 0 |
| Release | 6 / 0 | 9 / 0 |
| Debug with AddressSanitizer and UndefinedBehaviorSanitizer | 6 / 0 | 9 / 0 |

No final warning or sanitizer report observed. The first warning configuration attempted to set options on CTest utility targets. Using directory compile flags corrected configuration. The first historical build lacked cstddef. Passing the configured Apple SDK fixed the separate compiler invocation. The historical binary itself uses plain C++17. The active test executable uses the chosen build flags.

* Both phases exercise 215,040 mapping combinations and 3,072 length/offset/vault requests. The latter use deterministic stalls with seed 20261230. Final coverage adds 128 seeds 30100–30227 × three sequential requests = 384. Offers are held, host availability is forced within eight edges and result stalls are finite. Timeout is 5,000 steps for these bounded profiles.
* Python seed 20261207 checked 516 arbitrary-precision answers against the reference before and after, plus the integrated system after. Four signed extrema cases and four random cases per length include the full 128 pairs.
* Historical commit 595f24f3cb839c5362b638ea2e214877b4551d0c matched 160,192 records. The final trace also matched the previously saved file byte for byte. Seed 20261230 covers six block widths and all lengths. Records include issue, visible address, valid count, payload, acceptance, host ready/accept, pairs and both completions. The test needs a local history containing that commit.
* Release smoke before and after matched all 69 original fields in 363 rows from 126 runs. Final metrics also exercises three two-request trains. No extensive sweep performed.

Run from the repository root with fresh paths. For the baseline use the same commands in a separate source copy of 9631178. The historical comparison runs automatically in the final suite.

    cmake -S . -B ../verify-debug -DCMAKE_BUILD_TYPE=Debug
    cmake -S . -B ../verify-release -DCMAKE_BUILD_TYPE=Release
    cmake -S . -B ../verify-san -DCMAKE_BUILD_TYPE=Debug '-DCMAKE_CXX_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer'
    for b in ../verify-debug ../verify-release ../verify-san
    do
        cmake --build "$b" -j4 && ctest --test-dir "$b" --output-on-failure || exit 1
    done
    python3 scripts/smoke.py ../verify-release/hmc_bench > ../smoke.csv
    git diff --check

## E. Measurement examples

With the README timing-only train the first response arrives at 13. Three active samples out of 14 give 21.43% stage activity. One useful lane gives 3/56 or 5.36% useful utilization and 25% group fill. A full four-word group has equal stage and lane rates. One local addition consumes one sample. One read outstanding for three samples gives 3/56 window utilization. The first write occupies edges 10 through 39. Submission at 14 would issue at 16 but waits until 40. The second response at 51 yields 2/51 pairs per cycle, or 2/78 including drain. Writes off give the same first response and save 24 cycles on the second. A 40-edge gap avoids the conflict.

With the README 128-pair timed command without writes, all three split capacity stalls had one fitting fragment. Vault 0 used 43.24% of window capacity. Neither number measures bank activity or predicts a benefit from partial forwarding.

## F. Architecture compliance

| Contract | Status in tested scope | Evidence |
|---|---|---|
| MAC_X4B logical signed 32 × 32, 64-bit products, 72-bit sums, 1–128 | Verified | Extremes, cancellation, Python and direct oracle |
| G1 external memory, in-order 1/2/4 window, simultaneous channels and old credit | Verified | Window trace, retained snapshot, scripted and fixed timing |
| G2 vault-first offsets, 1/2/4 vaults, atomic four-word beats, FIFO 7 and 8, one group and one block, next-edge refill | Verified | Mapping, split denial, stalled payloads, bounded progress |
| G3 1/2/4 multipliers, two groups, serial overlap, 3/1/1 and variable delays, persistent round-robin shared addition | Verified | MAC trace, simultaneous grants test and result stalls |
| G4 optional local occupancy, no numerical mutation, other vault progress | Verified | Consecutive off/on, independent release and drain |
| G5 one active request, 32/64/128/256-byte blocks, validation before submission and next-edge restart | Verified | Invalid inputs and sequential tests |
| Evaluate then commit | Verified by review and directed traces | Single global increment, registered boundaries and independent snapshots |
| Physical encoding, calibrated HMC service and paper equivalence | Not verified | Outside the approved software baseline |

No G1–G5 inconsistency identified. Verification is sampled evidence, not a formal proof for all stalls or parameters.

## G. Remaining limitations

The manuscript describes parallel vault MACs with four multipliers and an accumulator and compares integer execution with Cortex-A8 and NEON. The [pinned simulator](upstream.md) performs command timing and tag gathering. It places bank bits below vault bits, and uses atmMUL+1 with service order giving completion at t+4 and a queued successor at t+9 in the documented path. Its last command can queue ACT and a 32-byte write while returning a response. Our vault-first numerical model uses explicit latency and a simple per-port reservation. No calibrated bank or link model exists.

Before Figure 6(a), confirm manuscript figure and source data, operation counts and total work, placement and mapping, vault/bank scale, service and write durations, host link traffic and serialization, final reduction, CPU and NEON setup, clock conversions, start/end and drain conventions, and acceptable deviation. Resolve prior upstream incomplete responses and aborts before using those data. No upstream sweep was repeated.

FIFO below seven is unsupported. See [P01–P24](HMC-MAC_Hyperparameters.md) for deferred options. Encoding, reset, tags, physical interfaces, synthesis and area remain open. Repeated runs reuse one workload, without host aggregation across independent results.

## H. Readiness

Functional, cycle and reproducibility checks support controlled experiments and student study within this scope. Start by tracing one offset request together. Then agree on equal-work workloads and endpoints before varying a single approved parameter. Keep paper calibration and RTL as separate gates.
