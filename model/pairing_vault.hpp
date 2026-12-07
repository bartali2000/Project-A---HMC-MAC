#pragma once

#include "single_vault.hpp"

#include <array>
#include <utility>

namespace hmc_mac::model {

using HostGroup = std::array<std::int32_t, 4>;

struct OperandPair {
    std::int32_t host;
    std::int32_t memory;
};

struct PairingEdge {
    VaultEdge reader;
    bool host_ready = false;
    bool host_accepted = false;
    std::vector<OperandPair> pairs;
    bool pairs_accepted = false;
    bool finished = false;
};

class PairingVault {
public:
    explicit PairingVault(SingleVault reader) : reader_(std::move(reader)) {}
    void start(std::size_t byte_address, std::size_t pair_count);

    // A stalled producer keeps offering the same group until host_accepted.
    PairingEdge step(const std::optional<HostGroup>& host, bool sink_ready);

private:
    SingleVault reader_;
    std::optional<HostGroup> host_;
    std::optional<BlockTransfer> block_;
    std::size_t host_index_ = 0;
    std::size_t block_index_ = 0;
    std::size_t remaining_ = 0;
};

}
