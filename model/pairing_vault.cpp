#include "pairing_vault.hpp"

#include <algorithm>
#include <stdexcept>

namespace hmc_mac::model {

void PairingVault::start(std::size_t byte_address, std::size_t pair_count) {
    if (remaining_ != 0) throw std::logic_error("Previous request still has pairs to deliver");
    reader_.start(byte_address, pair_count);
    remaining_ = pair_count;
}

PairingEdge PairingVault::step(const std::optional<HostGroup>& host, bool sink_ready) {
    PairingEdge edge;
    edge.host_ready = remaining_ != 0 && !host_;
    edge.host_accepted = edge.host_ready && host.has_value();
    edge.reader = reader_.step(!block_);

    // Only data buffered before this edge may appear at the output.
    if (host_ && block_) {
        const auto count = std::min({host_->size() - host_index_,
                                     block_->valid_words - block_index_, remaining_});
        for (std::size_t i = 0; i < count; ++i) {
            edge.pairs.push_back({(*host_)[host_index_ + i], block_->words[block_index_ + i]});
        }
        if (sink_ready) {
            edge.pairs_accepted = true;
            remaining_ -= count;
            host_index_ += count;
            block_index_ += count;
            edge.finished = remaining_ == 0;
            if (host_index_ == host_->size() || edge.finished) host_.reset();
            if (block_index_ == block_->valid_words) block_.reset();
        }
    }

    if (edge.host_accepted) {
        host_ = host;
        host_index_ = 0;
    }
    if (edge.reader.accepted) {
        block_ = edge.reader.response;
        block_index_ = 0;
    }
    return edge;
}

}
