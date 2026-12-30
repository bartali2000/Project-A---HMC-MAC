# Project-A---HMC-MAC
The C++ model streams signed host words and memory blocks through one, two or four independent vaults. A shared adder combines the local dot products. An independent arithmetic reference checks the numerical results. The original single-vault experiment is retained for timing regression.

## Development

Use CMake 3.20+, a C++17 compiler with signed __int128 (Apple Clang, Clang or GCC on supported targets), and Python 3 for independent test expectations. Open the repository root in VS Code. Install the Microsoft C/C++ extension and optionally CMake Tools. Select the matching compiler kit, configure, build and run CTest from the integrated terminal.

    cmake -S . -B build
    cmake --build build
    ctest --test-dir build --output-on-failure

For configuration-specific checks add -DCMAKE_BUILD_TYPE=Debug or Release at configure time and use separate build directories. To fetch the optional upstream source run git submodule update --init. The reference has no upstream dependency.

See [architecture](docs/architecture.md), [decisions](docs/decisions.md), [supervisor questions](docs/HMC-MAC_Open_Questions.md) and [upstream investigation](docs/upstream.md).

The [9 December decision log](docs/decisions.md) records the future architecture and team milestones. The [write-back investigation](docs/upstream.md) explains when the researchers’ simulator sends a response and what its queued write models.

## December 30 study guide

Read model/scripted_memory.hpp and its evaluate/commit implementation first. Follow a request through model/single_vault.cpp, then trace the two local buffers in model/pairing_vault.cpp alongside tests/test_operand_pairing.cpp. Study model/address_mapping.cpp separately with tests/test_address_mapping.cpp. The mapping calculation is verified independently of the running single-vault experiment. See [architecture](docs/architecture.md) for edge examples and the implementation plan and [open questions](docs/HMC-MAC_Open_Questions.md) for G1–G5.

## Integrated model and measurements

1. Start with the 24-byte example in tests/test_address_mapping.cpp. In model/system.cpp follow start(), descriptor dispatch and evaluate_host(). The clock advances once per step().
2. In model/supply.cpp trace blocks_left_, outstanding_, receive_offset_ and the two buffer indices. Compare window_trace() in tests/test_cycle_model.cpp.
3. In model/mac.cpp follow a held product through evaluate() and commit(). Compare mac_trace(), then follow commit_return() in system.cpp and the arbitration and write traces in tests/test_cycle_model.cpp.
4. Use the [measurement definitions](docs/architecture.md) when interpreting the commands below. Run them from the repository root after building.

    ./build/hmc_bench supply 128 24 20261230 4 4 4 8 32 13 1 1 3 1 1
    ./build/hmc_bench timed 128 24 20261230 4 4 4 8 32 13 1 1 3 1 1
    ./build/hmc_bench timed 128 24 20261230 4 4 4 8 32 13 1 1 3 1 1 30
    python3 scripts/smoke.py ./build/hmc_bench > build/smoke.csv

Positional arguments are mode, useful pairs, starting byte address, seed, vaults, multipliers per vault, read window, FIFO words, block bytes, read latency, request spacing, response spacing, multiply latency, local add latency, shared add latency and optional write duration. Times are synthetic cycles. Omit the last argument for writes off. The benchmark uses a 256-word input image and accepts word-aligned starts from 0 through 512 bytes. The library accepts larger backing images. The test driver exits on invalid input, timeout or mismatch.

## Stabilized model

Read the [review and learning guide](docs/review.md), [parameter registry](docs/HMC-MAC_Hyperparameters.md) and [CSV definitions](docs/architecture.md#benchmark-csv). Full CTest requires Git history including 595f24f. The historical test reads four source files with git show into temporary storage. It never switches branches.

To repeat the same workload twice with no idle edges, append a write duration or off, then a repeat count and an idle gap. These commands use identical inputs.

    ./build/hmc_bench timed 1 0 20261230 1 4 4 7 32 3 1 1 3 1 1 off 2 0
    ./build/hmc_bench timed 1 0 20261230 1 4 4 7 32 3 1 1 3 1 1 30 2 0

Use the final request's vault 0 row for cumulative rates. Every request checks its own pairs and timed result. A run stops with an error on a mismatch. The driver limits a request to 100,000 steps and the gap to 100,000 idle edges. These are harness limits.
