#pragma once

#include "address_mapping.hpp"
#include "pairing_vault.hpp"
#include <deque>

namespace hmc_mac::model {

using Cycle = std::uint64_t;
using Words = std::vector<std::int32_t>;

// Provide either a finite delay script or a positive abstract read latency.
struct MemoryTiming {
    std::vector<unsigned> delays;
    unsigned latency = 0;
    unsigned request_ii = 1;
    unsigned response_ii = 1;
};

class WindowMemory {
public:
    WindowMemory(Words image, MemoryTiming timing, unsigned block_bytes, unsigned slots);
    void validate(std::size_t address, std::size_t blocks) const;
    ReadOutputs evaluate(Cycle t) const;
    void commit(Cycle t, ReadInputs inputs);
    void start_write(Cycle t, unsigned duration);
    Cycle release() const { return write_release_; }
    const Words& image() const { return image_; }

private:
    struct Read {
        Cycle due;
        Words data;
    };
    Words image_;
    MemoryTiming timing_;
    unsigned bytes_, slots_;
    std::size_t cursor_ = 0;
    std::deque<Read> reads_;
    Cycle next_issue_ = 0, next_return_ = 0, write_release_ = 0;
};

struct SupplyEdge {
    ReadInputs inputs;
    // Own visible data even when a test keeps this edge past memory commit.
    struct {
        bool request_ready;
        std::optional<Words> response;
    } outputs;
    bool issued = false, received = false, reader_done = false;
    std::size_t useful_words = 0;
    bool window_full = false, host_empty = false, memory_empty = false;
    unsigned packed = 0;
    std::vector<OperandPair> pairs;
    bool accepted = false, pairing_done = false;
};

// One local descriptor. FIFO storage belongs to the RCL.
class Supply {
public:
    Supply(unsigned block_bytes, unsigned limit);
    void start(VaultDescriptor descriptor);
    SupplyEdge evaluate(ReadOutputs memory, std::size_t fifo_words, unsigned width,
                        bool sink_ready) const;
    void commit(const SupplyEdge& edge, std::deque<std::int32_t>& fifo);
    unsigned outstanding() const { return outstanding_; }
    bool active() const { return remaining_ != 0; }

private:
    unsigned bytes_, limit_, outstanding_ = 0;
    std::size_t issue_address_ = 0, blocks_left_ = 0;
    std::size_t receive_offset_ = 0, words_to_receive_ = 0;
    std::size_t unpacked_ = 0, remaining_ = 0;
    HostGroup host_{};
    Words block_;
    std::size_t host_at_ = 0, host_end_ = 0, block_at_ = 0, block_end_ = 0;
};

}
