# Project change history

Read this file to understand how the project reached its current state. Entries follow the order of the work. Times below are local commit times in Israel. Workspace moves have no Git timestamp.

## 2026-12-07 · 11:11 · Project setup · 208655d

The team repository started with a README at d4832e5. Created the local dev/initial-reference branch and kept the original README text. Added CMake and CTest so the project builds and tests from the root. The configure step checks that the C++17 compiler supports 128-bit integers. Added build and VS Code instructions, ignored generated files, and reserved directories for later work.

Recorded the approved hardware baseline and the decisions requiring student review. The initial brief supplied the baseline because the project requirements documents were unavailable. Four vaults are planned. The rtl directory reserves space for future hardware code. See [architecture](docs/architecture.md) and [decisions](docs/decisions.md).

## 2026-12-07 · 11:12 · Exact arithmetic · c285295

Added [the reference implementation](reference/arithmetic_reference.cpp) to calculate the expected signed dot product independently of the hardware model. Each input is widened before multiplication. A sum of 128 products can reach 2^69, so the reference uses signed 128-bit arithmetic and converts the result to decimal without losing bits. Empty, oversized and unequal vectors raise a software exception. Hardware error handling is still open.

Added directed C++ tests and a seeded Python comparison covering every valid request length. Both test suites passed in Debug, Release and sanitizer builds. This gives future RTL tests an independent expected answer.

## 2026-12-07 · 11:14 · Researchers’ simulator · 83a0c46

Added the original simulator as a pinned Git submodule under third_party/hmc-mac so experiments can use the same source revision. Apple Clang built the original code after the default GCC build failed on an SDK header. The original simulator models request timing and response tracking. Our separate reference supplies the numerical answer.

Added a [repeatable experiment script](scripts/upstream_sweep.py), [measured counts](results/upstream-counts.csv), [source investigation](docs/upstream.md) and [questions for the supervisor](docs/HMC-MAC_Open_Questions.md). The four-pair smoke request returned in 41.5 simulated ns. The first sweep completed counts 1–120. Counts 121–128 returned no response in the measurement window. A repeat aborted at count 7 for an unresolved reason. These measurements are exploratory. Paper reproduction remains open.

## 2026-12-07 · 11:18 · First single-vault reader · 0187677

After student approval, added [SingleVault](model/single_vault.cpp) and a CMake test target. The reader fetches one aligned block at a time, initially 32 bytes. Each test supplies the response delay. The reader holds a returned block until the receiver accepts it and reports how many words are useful in the final block. This makes timing and stalls easy to check by hand before choosing a MAC pipeline.

The [timing test](tests/test_single_vault.cpp) checks two reads for ten words, stalled data, the final two valid words, a subsequent request, and a full 128-word request with a different block size. All three CTest suites passed in Debug, Release and sanitizer builds. The reader and arithmetic reference still run independently. Pairing memory words with host words is the next missing function. Also updated the working agreement to use short, plain English.

## 2026-12-07 · Desktop move

Moved the checkout and its local Git history to ~/Desktop/Project-A---HMC-MAC at the student’s request. Preserved previous generated build directories under build-before-move and rebuilt from the new path because CMake caches absolute paths. All three suites passed there. Verified read access to the team GitHub remote. The development commits remained local.

## 2026-12-07 · Project handoff log

Created this history and updated [the working agreement](AGENTS.md) at the student’s request. Future contributors should read the log first and append a dated entry with every project change so a later chat can explain the code and its rationale.

## 2026-12-07 · Single-vault operand pairing

Added [PairingVault](model/pairing_vault.cpp) and its [interface](model/pairing_vault.hpp) around the existing reader. It holds one host group and one memory block, matches signed words in order, and advances only when the consumer accepts the pairs. The request length excludes padding. Buffer sizes follow the approved first experiment. The software grouping convention is recorded in docs/decisions.md. MAC arithmetic and timing are still separate.

Registered a [CTest case](tests/test_operand_pairing.cpp) in CMakeLists.txt for the ten-pair hand trace, stalled output, a second request, delayed host input, and 128 pairs across mismatched group and block boundaries.
Verification: all four CTest suites passed in Debug, Release and Debug with address and undefined-behavior sanitizers.

## 2026-12-07 · Decision approval rule

Updated AGENTS.md at the students’ request to require explicit approval for new architecture and software design choices. Present the options and ask a concrete question before implementation so the students own the decisions. Reviewed the rule and checked the documentation diff.

## 2026-12-07 · Stabilization review from 49931204d957ae1ff8380da0177d4aa8f964b49e

* Reliability corrections: scripts/upstream_sweep.py bounds each run to 60 seconds, reports count and diagnostics, and rejects malformed fields and inconsistent completed samples. A new repeat returned four rows then aborted at count 5, as recorded in docs/upstream.md. The researchers' code, license, pin and historical CSV were preserved. The abort remains unexplained.
* Verification improvements: tests/test_single_vault.cpp checks optional responses before access and covers invalid inputs, resource limits, idle and busy states, a five-edge delay, and reuse. tests/test_operand_pairing.cpp checks all lengths under seeded delays and stalls, tracks expected words independently, checks completion, and labels the synthetic 12-byte stress case. tests/test_arithmetic_reference.cpp isolates length mismatch from empty input.
* Behavior-preserving cleanup: CMakeLists.txt groups test targets. README.md states the implemented scope. docs/architecture.md explains the two completion edges, refill timing and persistent reader state. docs/HMC-MAC_Open_Questions.md identifies the missing original question list and asks which timings should become acceptance criteria.
* Verification: four baseline suites passed. Four suites passed in Debug, Release and combined ASan/UBSan after strengthening coverage. Reviewed and retained the reference, Python oracle, both model implementations and public headers, decision log, working agreement, ignore rules, submodule setup and placeholders. No architecture change or new requirement acceptance. RTL protocols, datapath timing and paper reproduction remain open.

## 2026-12-09 · Post-meeting alignment from cabefd346c64fbc451f05e604f759dc250d723d5

Reviewed the six supplied project-context files, paper §3.4, meeting guidance, working agreement, historical decisions, first-party model, reference, tests and pinned upstream path. The later submitted requirements revision mentioned in the addendum was unavailable. The meeting summary is the engineering source; private transcript material was excluded from the commit.

* docs/decisions.md records team decisions D1–D6 and milestone dates. docs/architecture.md reconciles multiplier count, basic mapping, external memory migration, reduction evaluation and throughput per area. README.md links the review. AGENTS.md directs future work to the dated decisions and protects transcript privacy.
* docs/HMC-MAC_Open_Questions.md preserves the historical shortlist and distinguishes the meeting IDs, settled directions and pending choices. Figure 6(a) protocol and prior upstream aborts remain open.
* docs/upstream.md traces the MAC-specific 32-byte write from the last serviced command through scheduling and DRAM timing. The response can precede write completion. No numerical store was identified. Timing-only resource occupancy is a proposal for student approval.
* The reference computes exact values, SingleVault supplies scripted reads, and PairingVault supplies matched operands. None conflicts with D1–D6. Production code, public interfaces, tests, submodule pin and original CSV required no edits. No R1–R8 closure is claimed.
* Baseline and final builds used Apple Clang 21, CMake and CTest. Commands from the session workspace: cmake -S ~/Desktop/Project-A---HMC-MAC -B work/dec9-base; cmake --build work/dec9-base -j4; ctest --test-dir work/dec9-base --output-on-failure. Repeated with directories work/dec9-Debug and work/dec9-Release using the matching CMAKE_BUILD_TYPE; work/dec9-San used Debug and CMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer". All four suites passed in each build. git diff --check passed.

## 2026-12-09 · Team approval of timing-only write-back

Recorded the approved future paper-reproduction behavior in docs/decisions.md and closed meeting question Q12 in docs/HMC-MAC_Open_Questions.md. The response may precede write completion; resource release is measured separately. Numerical memory writes and a fixed response penalty are excluded. The next memory/controller separation awaits explicit interface approval and must preserve the existing traces and behavior. Documentation only; verified the three-file diff with git diff --check.

## 2026-12-30 · M1 preflight

Started at 595f24f3cb839c5362b638ea2e214877b4551d0c on dev/initial-reference. Preserved the local December 9 edits to this log, the question list and the decision log. The upstream pin was 35174c803dc9053957c277cbf5e62e5c00859aa3. Read the implementation brief and nine context files. The preliminary requirements snapshot leaves reset and tag encoding open. The final submitted version was unavailable.

Recorded approved target choices in docs/decisions.md and pending edge contracts in docs/HMC-MAC_Open_Questions.md. Before edits, Debug, Release and combined AddressSanitizer/UndefinedBehaviorSanitizer passed 4/4 each. Apple Clang 21.0.0 on arm64 accepted C++17 and signed __int128. CMake/CTest 3.31.3 selected Python 3.9.23 (shell Python 3.15.2).

### Stage 1 · Scripted memory extraction

Added model/scripted_memory.hpp and .cpp for the immutable memory image, script, countdown and held block. model/single_vault.hpp and .cpp now separate read control from the simulation adapter. model/pairing_vault.cpp resolves the reader and pair transfers before committing the edge. CMakeLists.txt builds the new service. tests/test_single_vault.cpp directly exercises the two channels under stalls. Existing public calls and the original aligned timing contract are preserved.

Debug passed 4/4. A temporary differential harness linked against the pre-edit and post-edit libraries produced 160,192 identical edge records (cmp). Seed 20261230, all lengths 1–128, 12/16/32/64/128/256-byte blocks, sequential starts, varying delays, host gaps and downstream stalls. Compared request issue, response address/data/count/acceptance, host readiness/acceptance, pair values/acceptance and both completion events.

### Mapping and approval checkpoint

Added model/address_mapping.hpp/.cpp, tests/test_address_mapping.cpp and CMake registration. Checked 215,040 ranges using independent local images, plus the 24-byte example, overflow and alignment. All five suites passed in fresh Debug, Release and combined sanitizer builds. README.md and docs/architecture.md describe the extraction, study order and P01–P24 status. The students then approved G1–G5 together. See docs/decisions.md and docs/HMC-MAC_Open_Questions.md.

### Stage 2 · Supply

model/supply.hpp and .cpp add bounded ordered memory and controller issue/receive progress, offset-aware pairing and pre-edge packing. Registered tests/test_cycle_model.cpp in CMakeLists.txt for window fill, blocked younger returns, stalled data, offsets and simultaneous transfers.

### Stage 3 · Local arithmetic

Stage 2 Debug passed 6/6. Added model/mac.hpp and .cpp, registered the source in CMakeLists.txt and extended tests/test_cycle_model.cpp. Verify overlap, held products, serial retirement, output stalls and a fresh accumulator. A separate local harness uses preloaded test operands to isolate the MAC and supply path with all three widths.

### Stages 4–5 · Integrated clock and resource timing

Local stage Debug passed 6/6. model/system.hpp and .cpp connect descriptor dispatch, atomic host routing, per-vault progress, round-robin returns and the final adder. CMakeLists.txt includes the system. The external service in model/supply.cpp supports explicit latency and issue spacing or a finite delay list, plus optional write occupancy. All modes share the same data contract.

### Stage 6 · Matched measurements

The first integrated Debug run passed 6/6, including 3,072 sequential requests, oracle comparisons, delayed hosts, held results and write contention in tests/test_cycle_model.cpp. Added the CMake hmc_bench target, scripts/benchmark.cpp and scripts/smoke.py to compare cold-start supply and compute, checking every accepted pair and every numerical result. Explicit synthetic service inputs avoid attributing a measured frequency or latency to the hardware.

### Stage 7 · Verification and study handoff

Updated README.md with build, benchmark and reading order; docs/architecture.md with ownership, signals, P01–P24 support, traces, measurement definitions and resource proxies; docs/upstream.md and docs/HMC-MAC_Open_Questions.md with current status. model/system.hpp exposes idle separately from active so the test can check drain after response. tests/test_cycle_model.cpp checks simultaneous eligible results, rotating priority, serial sums across the signed extremes, offset and capacity stalls, invalid configurations and preserved memory. The regression and integrated systems use separate control state. The simulation traverses active descriptor ports in ascending order after submission and starts return priority at zero, retaining rotation across requests.

During measurement review the multiplier counter omitted the issue interval. Corrected scripts/benchmark.cpp and checked active cycles against group count times M in scripts/smoke.py, along with local add cycles against retired products times A. This affected counters only. The driver passed 126 cold-start runs (363 vault rows). The final comparison to the original 160,192 edge records also matched exactly.

Commands from the session workspace, replacing NAME by m1-before or m1-verified and MODE by Debug, Release or San. San uses Debug plus the flags below. For normal builds omit the flags and use the matching build type.

    cmake -S ~/Desktop/Project-A---HMC-MAC -B work/NAME-MODE -DCMAKE_BUILD_TYPE=Debug '-DCMAKE_CXX_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer'
    cmake --build work/NAME-MODE -j4
    ctest --test-dir work/NAME-MODE --output-on-failure
    python3 ~/Desktop/Project-A---HMC-MAC/scripts/smoke.py work/m1-verified-Release/hmc_bench > work/verified-smoke.csv

Before: 4/4 in all three builds. After: 6/6 in all three builds. The 516-case Python comparison remained independent. R1 software has exact numerical checks, R2 has routing and one-shot ownership checks, and R3 has scripted and abstract timing traces. RTL verification, physical timing, sustained workload studies and R4 paper matching remain outside these results. No production path calls the reference.

## 2026-12-30 · Stabilization review

* Model safety. In model/supply.hpp and .cpp retain visible data by value across commit, reject incomplete responses, bad widths and wrapping local ranges. Check remaining host and memory counts. In model/mac.cpp validate sum inputs before addition and conserve both product groups. In model/system.hpp and .cpp check FIFO bounds, result ownership and pair totals and expose asymmetric split blocking. These checks protect standalone use and Release builds. No timing policy changed.
* Verification. CMakeLists.txt enables warnings and adds tests/legacy_trace.cpp and tests/legacy_compare.py for reproducible comparison against 595f24f plus the smoke check. The baseline passed 6/6 three times and reproduced the saved 126 workloads. See the final review for commands and results.

* Tests. tests/test_cycle_model.cpp adds independent vault progress during writes, saved response lifetime, invalid range and bounds, stalled payload checks and 384 randomized requests with bounded stalls and failure context. tests/integrated_batch.cpp runs the Python vectors through the actual system. CMake now passes the Apple SDK path to the historical compiler after the standalone build failed to locate standard headers. Warning flags apply during compilation only.
* Measurement. scripts/benchmark.cpp and scripts/smoke.py append lane and group efficiency, shared activity, atomic stall detail, actual useful response words from Supply and System, window occupancy, unused words, endpoints and repeated workloads. The same system persists across requests. Existing cold fields remain available. No changes to arithmetic or edge scheduling.
* Handoff. Updated README.md, docs/architecture.md, docs/decisions.md and docs/HMC-MAC_Open_Questions.md. Added docs/HMC-MAC_Hyperparameters.md, docs/review.md and results/sequential.csv to preserve the parameter status, review, learning path and one reproducible train. Final Debug, Release and ASan+UBSan passed 9/9 each. All 160,192 historical records and all original fields in 363 smoke rows matched. The later submitted document and calibrated paper timings remain unavailable. No new architectural decision, upstream edit or RTL work.
