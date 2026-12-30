#include "supply.hpp"
#include <algorithm>
#include <limits>
#include <utility>
#include <stdexcept>

namespace hmc_mac::model {

WindowMemory::WindowMemory(Words image, MemoryTiming timing, unsigned bytes, unsigned slots)
    : image_(std::move(image)), timing_(std::move(timing)), bytes_(bytes), slots_(slots) {
    if (!bytes || bytes % 4 || !slots || !timing_.request_ii || !timing_.response_ii ||
        timing_.delays.empty() != (timing_.latency > 0) ||
        std::find(timing_.delays.begin(), timing_.delays.end(), 0) != timing_.delays.end())
        throw std::invalid_argument("Expected one positive latency source and positive intervals");
}

void WindowMemory::validate(std::size_t address, std::size_t blocks) const {
    const auto first = address / bytes_;
    const auto available = image_.size() / (bytes_ / 4);
    if (address % bytes_ || first > available || blocks > available - first)
        throw std::out_of_range("Missing aligned memory block");
    if (!timing_.delays.empty() && blocks > timing_.delays.size() - cursor_)
        throw std::out_of_range("Delay script exhausted");
}

ReadOutputs WindowMemory::evaluate(Cycle t) const {
    const bool ready = reads_.size() < slots_ && t >= next_issue_ && t >= write_release_;
    const bool valid = !reads_.empty() && reads_.front().due <= t && t >= next_return_;
    return {ready, valid ? &reads_.front().data : nullptr};
}

void WindowMemory::commit(Cycle t, ReadInputs inputs) {
    const auto signals = evaluate(t);
    if (signals.request_ready && inputs.address) {
        validate(*inputs.address, 1);
        const auto first = image_.begin() + *inputs.address / 4;
        const auto delay = timing_.latency ? timing_.latency : timing_.delays[cursor_++];
        reads_.push_back({t + delay, Words(first, first + bytes_ / 4)});
        next_issue_ = t + timing_.request_ii;
    }
    if (signals.response && inputs.response_ready) {
        reads_.pop_front();
        next_return_ = t + timing_.response_ii;
    }
}

void WindowMemory::start_write(Cycle t, unsigned duration) {
    if (!duration || t < write_release_ || !reads_.empty())
        throw std::logic_error("Write requires a free vault and positive duration");
    write_release_ = t + duration;
}

Supply::Supply(unsigned bytes, unsigned limit) : bytes_(bytes), limit_(limit) {
    if (!bytes || bytes % 4 || !limit) throw std::invalid_argument("Invalid read window");
}

void Supply::start(VaultDescriptor descriptor) {
    if (active()) throw std::logic_error("Supply still active");
    if (!descriptor.pair_count || descriptor.pair_count > 128 || descriptor.local_start % 4)
        throw std::invalid_argument("Invalid local descriptor");
    if (descriptor.local_start > std::numeric_limits<std::size_t>::max() -
                                     (4 * descriptor.pair_count - 1))
        throw std::overflow_error("Local request exceeds address range");
    receive_offset_ = descriptor.local_start % bytes_ / 4;
    issue_address_ = descriptor.local_start - receive_offset_ * 4;
    remaining_ = unpacked_ = words_to_receive_ = descriptor.pair_count;
    blocks_left_ = 1 + (receive_offset_ + remaining_ - 1) / (bytes_ / 4);
}

SupplyEdge Supply::evaluate(ReadOutputs memory, std::size_t fifo_words, unsigned width,
                            bool sink_ready) const {
    SupplyEdge e{};
    if (!width || width > host_.size()) throw std::invalid_argument("Invalid sink width");
    e.outputs.request_ready = memory.request_ready;
    if (memory.response) {
        if (memory.response->size() != bytes_ / 4) throw std::invalid_argument("Incomplete block");
        e.outputs.response = *memory.response;
    }
    if (!active()) return e;
    e.host_empty = host_at_ == host_end_;
    e.memory_empty = block_at_ == block_end_;
    e.window_full = blocks_left_ && outstanding_ == limit_;
    if (blocks_left_ && !e.window_full) e.inputs.address = issue_address_;
    e.inputs.response_ready = outstanding_ && e.memory_empty;
    e.issued = e.inputs.address && memory.request_ready;
    e.received = e.inputs.response_ready && memory.response;
    if (e.received) e.useful_words = std::min(words_to_receive_, bytes_ / 4 - receive_offset_);
    e.reader_done = e.received && words_to_receive_ <= bytes_ / 4 - receive_offset_;

    const auto needed = std::min(host_.size(), unpacked_);
    if (e.host_empty && fifo_words >= needed) e.packed = needed;
    const auto count = std::min<std::size_t>({width, host_end_ - host_at_, block_end_ - block_at_});
    for (std::size_t i = 0; i < count; ++i)
        e.pairs.push_back({host_[host_at_ + i], block_[block_at_ + i]});
    e.accepted = count && sink_ready;
    e.pairing_done = e.accepted && count == remaining_;
    return e;
}

void Supply::commit(const SupplyEdge& e, std::deque<std::int32_t>& fifo) {
    if ((e.issued && (!blocks_left_ || outstanding_ >= limit_)) ||
        (e.received && (!outstanding_ || !e.outputs.response)) ||
        e.packed > fifo.size() || e.packed > unpacked_ ||
        (e.accepted && e.pairs.size() > remaining_))
        throw std::logic_error("Invalid supply transfer");
    if (e.issued) {
        ++outstanding_;
        if (--blocks_left_) issue_address_ += bytes_;
    }
    if (e.received) {
        --outstanding_;
        block_ = *e.outputs.response;
        block_at_ = receive_offset_;
        const auto used = e.useful_words;
        block_end_ = block_at_ + used;
        words_to_receive_ -= used;
        receive_offset_ = 0;
    }
    if (e.packed) {
        host_at_ = 0;
        host_end_ = e.packed;
        for (unsigned i = 0; i < e.packed; ++i) {
            host_[i] = fifo.front();
            fifo.pop_front();
        }
        unpacked_ -= e.packed;
    }
    if (e.accepted) {
        host_at_ += e.pairs.size();
        block_at_ += e.pairs.size();
        remaining_ -= e.pairs.size();
    }
    if (remaining_ != unpacked_ + (host_end_ - host_at_) ||
        remaining_ != words_to_receive_ + (block_end_ - block_at_))
        throw std::logic_error("Lost host or memory words");
}

}
