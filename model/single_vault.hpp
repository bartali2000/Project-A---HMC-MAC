#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace hmc_mac::model {

// Memory starts at byte address zero. Each read returns a full block.
struct BlockTransfer {
    std::size_t byte_address;
    std::vector<std::int32_t> words;
    std::size_t valid_words;
};

// Signals sampled at this edge. A response stays visible while the sink stalls.
struct VaultEdge {
    std::size_t cycle;
    std::optional<std::size_t> read_address;
    std::optional<BlockTransfer> response;
    bool accepted;
    bool finished;
};

class SingleVault {
public:
    SingleVault(std::vector<std::int32_t> memory, std::vector<unsigned> read_delays,
                std::size_t block_bytes = 32);

    // Test driver submits one aligned range before stepping the clock.
    void start(std::size_t byte_address, std::size_t pair_count);
    VaultEdge step(bool sink_ready);

private:
    std::vector<std::int32_t> memory_;
    std::vector<unsigned> delays_;
    std::size_t block_bytes_;
    std::size_t cycle_ = 0;
    std::size_t reads_issued_ = 0;
    std::size_t address_ = 0;
    std::size_t remaining_words_ = 0;
    std::optional<BlockTransfer> pending_;
    unsigned wait_edges_ = 0;
};

}
