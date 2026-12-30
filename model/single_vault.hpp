#pragma once

#include "scripted_memory.hpp"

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

// Controller state contains addresses and counts only.
class ReadController {
    friend class SingleVault;
    explicit ReadController(std::size_t block_bytes) : block_bytes_(block_bytes) {}
    std::size_t remaining_words() const { return remaining_words_; }
    bool active() const { return remaining_words_ != 0; }
    void start(std::size_t address, std::size_t words);
    ReadInputs evaluate(bool sink_ready) const;
    BlockTransfer describe(const std::vector<std::int32_t>& words) const;
    void commit(const VaultEdge& edge);

    std::size_t block_bytes_;
    std::size_t address_ = 0;
    std::size_t remaining_words_ = 0;
    bool outstanding_ = false;
};

// Regression simulation environment. Both participants sample the same edge.
class SingleVault {
public:
    SingleVault(std::vector<std::int32_t> memory, std::vector<unsigned> read_delays,
                std::size_t block_bytes = 32);

    // Test driver submits one aligned range before stepping the clock.
    void start(std::size_t byte_address, std::size_t pair_count);
    VaultEdge step(bool sink_ready);

private:
    friend class PairingVault;
    VaultEdge evaluate(bool sink_ready) const;
    void commit(const VaultEdge& edge, bool sink_ready);

    ScriptedMemory memory_;
    ReadController controller_;
    std::size_t block_bytes_;
    std::size_t cycle_ = 0;
};

}
