#include "scripted_memory.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace hmc_mac::model {

ScriptedMemory::ScriptedMemory(std::vector<std::int32_t> image, std::vector<unsigned> delays,
                               std::size_t block_bytes)
    : image_(std::move(image)), delays_(std::move(delays)), block_bytes_(block_bytes) {
    if (block_bytes == 0 || block_bytes % sizeof(std::int32_t) != 0) {
        throw std::invalid_argument("Block size must be a positive multiple of four bytes");
    }
    if (std::find(delays_.begin(), delays_.end(), 0u) != delays_.end()) {
        throw std::invalid_argument("Every scripted delay must be positive");
    }
}

void ScriptedMemory::validate_range(std::size_t first_byte, std::size_t blocks) const {
    if (first_byte % block_bytes_ != 0) {
        throw std::invalid_argument("Expected an aligned block address");
    }
    const auto first_block = first_byte / block_bytes_;
    const auto available = image_.size() / (block_bytes_ / sizeof(std::int32_t));
    if (first_block > available || blocks > available - first_block) {
        throw std::out_of_range("Memory image must contain every full block read");
    }
    if (blocks > delays_.size() - reads_issued_) {
        throw std::out_of_range("Supply a delay for each read");
    }
}

ReadOutputs ScriptedMemory::evaluate() const {
    const bool visible = pending_ && wait_edges_ == 0;
    return {!pending_, visible ? &*pending_ : nullptr};
}

void ScriptedMemory::commit(const ReadInputs& inputs) {
    const auto outputs = evaluate();
    if (inputs.address && outputs.request_ready) {
        validate_range(*inputs.address, 1);
        const auto first = image_.begin() + *inputs.address / sizeof(std::int32_t);
        pending_.emplace(first, first + block_bytes_ / sizeof(std::int32_t));
        // The next evaluation observes edge t+1. D=1 must already be visible then.
        wait_edges_ = delays_[reads_issued_++] - 1;
    } else if (wait_edges_ > 0) {
        --wait_edges_;
    } else if (outputs.response && inputs.response_ready) {
        pending_.reset();
    }
}

}
