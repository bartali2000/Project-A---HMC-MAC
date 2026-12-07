#include "single_vault.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace hmc_mac::model {
SingleVault::SingleVault(std::vector<std::int32_t> memory,
                         std::vector<unsigned> read_delays, std::size_t block_bytes)
    : memory_(std::move(memory)), delays_(std::move(read_delays)), block_bytes_(block_bytes) {
    if (block_bytes == 0 || block_bytes % sizeof(std::int32_t) != 0) {
        throw std::invalid_argument("Block size must be a positive multiple of four bytes");
    }
    if (std::find(delays_.begin(), delays_.end(), 0u) != delays_.end()) {
        throw std::invalid_argument("Every scripted delay must be positive");
    }
}

void SingleVault::start(std::size_t byte_address, std::size_t pair_count) {
    if (remaining_words_ != 0) throw std::logic_error("Vault already active");
    if (pair_count == 0 || pair_count > 128 || byte_address % block_bytes_ != 0) {
        throw std::invalid_argument("Expected an aligned request with 1 to 128 pairs");
    }
    const auto block_words = block_bytes_ / sizeof(std::int32_t);
    const auto blocks = 1 + (pair_count - 1) / block_words;
    const auto first_block = byte_address / block_bytes_;
    const auto available_blocks = memory_.size() / block_words;
    if (first_block > available_blocks || blocks > available_blocks - first_block) {
        throw std::out_of_range("Memory image must contain every full block read");
    }
    if (blocks > delays_.size() - reads_issued_) {
        throw std::out_of_range("Supply a delay for each read");
    }
    address_ = byte_address;
    remaining_words_ = pair_count;
}

VaultEdge SingleVault::step(bool sink_ready) {
    VaultEdge edge{cycle_++, {}, {}, false, false};
    if (remaining_words_ == 0) return edge;

    if (!pending_) {
        const auto words = block_bytes_ / sizeof(std::int32_t);
        const auto first = memory_.begin() + address_ / sizeof(std::int32_t);
        pending_ = BlockTransfer{address_, {first, first + words}, std::min(words, remaining_words_)};
        edge.read_address = address_;
        // A delay of one makes the response visible on the very next edge.
        wait_edges_ = delays_[reads_issued_++] - 1;
    } else if (wait_edges_ > 0) {
        --wait_edges_;
    } else {
        edge.response = pending_;
        if (sink_ready) {
            edge.accepted = true;
            remaining_words_ -= pending_->valid_words;
            edge.finished = remaining_words_ == 0;
            if (!edge.finished) address_ += block_bytes_;
            pending_.reset();
        }
    }
    return edge;
}
}
