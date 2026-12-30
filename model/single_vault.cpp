#include "single_vault.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace hmc_mac::model {

void ReadController::start(std::size_t address, std::size_t words) {
    address_ = address;
    remaining_words_ = words;
}

ReadInputs ReadController::evaluate(bool sink_ready) const {
    ReadInputs inputs{{}, outstanding_ && sink_ready};
    if (active() && !outstanding_) inputs.address = address_;
    return inputs;
}

BlockTransfer ReadController::describe(const std::vector<std::int32_t>& words) const {
    return {address_, words, std::min(words.size(), remaining_words_)};
}

void ReadController::commit(const VaultEdge& edge) {
    if (edge.read_address) outstanding_ = true;
    if (edge.accepted) {
        outstanding_ = false;
        remaining_words_ -= edge.response->valid_words;
        if (active()) address_ += block_bytes_;
    }
}

SingleVault::SingleVault(std::vector<std::int32_t> memory,
                         std::vector<unsigned> read_delays, std::size_t block_bytes)
    : memory_(std::move(memory), std::move(read_delays), block_bytes),
      controller_(block_bytes), block_bytes_(block_bytes) {}

void SingleVault::start(std::size_t byte_address, std::size_t pair_count) {
    if (controller_.active()) throw std::logic_error("Vault already active");
    if (pair_count == 0 || pair_count > 128 || byte_address % block_bytes_ != 0) {
        throw std::invalid_argument("Expected an aligned request with 1 to 128 pairs");
    }
    const auto block_words = block_bytes_ / sizeof(std::int32_t);
    memory_.validate_range(byte_address, 1 + (pair_count - 1) / block_words);
    controller_.start(byte_address, pair_count);
}

VaultEdge SingleVault::evaluate(bool sink_ready) const {
    VaultEdge edge{cycle_, {}, {}, false, false};
    const auto inputs = controller_.evaluate(sink_ready);
    const auto outputs = memory_.evaluate();
    if (outputs.request_ready) edge.read_address = inputs.address;
    if (outputs.response) {
        edge.response = controller_.describe(*outputs.response);
        edge.accepted = inputs.response_ready;
        edge.finished = edge.accepted && edge.response->valid_words == controller_.remaining_words();
    }
    return edge;
}

void SingleVault::commit(const VaultEdge& edge, bool sink_ready) {
    memory_.commit(controller_.evaluate(sink_ready));
    controller_.commit(edge);
    ++cycle_;
}

VaultEdge SingleVault::step(bool sink_ready) {
    auto edge = evaluate(sink_ready);
    commit(edge, sink_ready);
    return edge;
}

}
