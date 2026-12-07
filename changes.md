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
