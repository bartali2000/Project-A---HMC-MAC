# Project-A---HMC-MAC
This project studies multiply-accumulate operations inside a Hybrid Memory Cube. The current C++ code includes an exact arithmetic reference, a single-vault read experiment and operand pairing. The cycle model ends when the consumer accepts the final pairs. MAC execution, multi-vault control and RTL are future milestones.

## Development

Use CMake 3.20+, a C++17 compiler with signed __int128 (Apple Clang, Clang or GCC on supported targets), and Python 3 for independent test expectations. Open the repository root in VS Code. Install the Microsoft C/C++ extension and optionally CMake Tools. Select the matching compiler kit, configure, build and run CTest from the integrated terminal.

    cmake -S . -B build
    cmake --build build
    ctest --test-dir build --output-on-failure

For configuration-specific checks add -DCMAKE_BUILD_TYPE=Debug or Release at configure time and use separate build directories. To fetch the optional upstream source run git submodule update --init. The reference has no upstream dependency.

See [architecture](docs/architecture.md), [decisions](docs/decisions.md), [supervisor questions](docs/HMC-MAC_Open_Questions.md) and [upstream investigation](docs/upstream.md).

The [9 December decision log](docs/decisions.md) records the future architecture and team milestones. The [write-back investigation](docs/upstream.md) explains when the researchers’ simulator sends a response and what its queued write models.
