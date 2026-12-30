#pragma once
#include "mac.hpp"

namespace hmc_mac::model {

struct Config {
    unsigned vaults = 4, block_bytes = 32, outstanding = 4, fifo_words = 8;
    unsigned lanes = 4, multiply_cycles = 3, add_cycles = 1, rcl_cycles = 1;
    bool supply_only = false;
    std::optional<unsigned> write_cycles;
    std::vector<MemoryTiming> memory; // one explicit profile per port
};

// Snapshots contain values only. A caller can retain them after the edge.
struct PortEdge {
    std::size_t fifo_words = 0, enqueued = 0, packed = 0;
    unsigned outstanding = 0;
    bool dispatch = false, waiting_host = false, waiting_memory = false;
    std::size_t useful_words = 0;
    bool window_full = false, issue_stall = false, response_stall = false;
    bool received = false, reader_done = false, pairing_done = false;
    std::optional<std::size_t> read;
    std::vector<OperandPair> pairs;
    bool accepted = false;
    MacEdge mac{};
    bool partial_accepted = false, write_started = false;
    Cycle release = 0;
};

struct SystemEdge {
    Cycle cycle = 0;
    bool submitted = false, host_ready = false, host_accepted = false;
    bool split = false, capacity_stall = false, rcl_commit = false, rcl_busy = false;
    bool asymmetric_stall = false;
    bool result_accepted = false, supply_done = false;
    std::optional<Sum> result;
    std::vector<PortEdge> ports;
};

class System {
public:
    System(Config config, const Words& image);
    // Submission is sampled at the next step. Report its edge to the caller.
    Cycle start(std::size_t start_byte, std::size_t pairs);
    SystemEdge step(const std::optional<HostGroup>& host, bool result_ready);
    bool active() const { return active_; }
    Cycle cycle() const { return cycle_; }
    Cycle release() const;
    bool idle() const { return !active_ && cycle_ >= release(); }
    const Words& image(unsigned port) const { return ports_.at(port).memory.image(); }

private:
    struct Port {
        WindowMemory memory;
        Supply supply;
        Mac mac;
        std::deque<std::int32_t> fifo;
        bool owes_result = false;
    };
    Config config_;
    std::vector<Port> ports_;
    std::vector<std::optional<VaultDescriptor>> descriptors_;
    Cycle cycle_ = 0, submitted_ = 0;
    std::size_t base_ = 0, length_ = 0, sent_ = 0, delivered_ = 0;
    unsigned pending_ = 0, rotation_ = 0;
    bool active_ = false, result_valid_ = false;
    Sum sum_ = 0, addend_ = 0;
    std::optional<Cycle> add_due_;

    void evaluate_host(SystemEdge& edge, bool offered, std::array<unsigned, 4>& destinations) const;
    void commit_return(SystemEdge& edge);
};

}
