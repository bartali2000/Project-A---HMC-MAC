#include "system.hpp"
#include <algorithm>
#include <utility>
#include <stdexcept>

namespace hmc_mac::model {

System::System(Config config, const Words& image) : config_(std::move(config)) {
    const auto& c = config_;
    const auto supported = [](unsigned n) { return n == 1 || n == 2 || n == 4; };
    if (!supported(c.vaults) || !supported(c.outstanding) || !supported(c.lanes) ||
        c.memory.size() != c.vaults || c.fifo_words < 7 || !c.rcl_cycles ||
        (c.write_cycles && (!*c.write_cycles || c.supply_only)))
        throw std::invalid_argument("Invalid vault, window, FIFO, timing or write configuration");
    if (c.block_bytes != 32 && c.block_bytes != 64 && c.block_bytes != 128 && c.block_bytes != 256)
        throw std::invalid_argument("Unsupported block size");

    std::vector<Words> local(c.vaults);
    for (std::size_t i = 0; i < image.size(); ++i)
        local[map_word(i * 4, c.block_bytes, c.vaults).vault].push_back(image[i]);
    for (unsigned v = 0; v < c.vaults; ++v) {
        ports_.push_back({WindowMemory(std::move(local[v]), c.memory[v], c.block_bytes, c.outstanding),
                          Supply(c.block_bytes, c.outstanding),
                          Mac(c.lanes, c.multiply_cycles, c.add_cycles), {}, false});
    }
}

Cycle System::start(std::size_t start_byte, std::size_t pairs) {
    if (active_) throw std::logic_error("Request in progress");
    const auto bytes = config_.block_bytes;
    auto work = describe_range(start_byte, pairs, bytes, config_.vaults);
    unsigned participants = 0;
    // Check every local range before changing any request state.
    for (unsigned v = 0; v < ports_.size(); ++v) {
        if (!work[v]) continue;
        const auto offset = work[v]->local_start % bytes;
        const auto blocks = 1 + (offset + work[v]->pair_count * 4 - 1) / bytes;
        ports_[v].memory.validate(work[v]->local_start - offset, blocks);
        ++participants;
    }
    descriptors_ = std::move(work);
    pending_ = participants;
    base_ = start_byte;
    length_ = pairs;
    sent_ = delivered_ = 0;
    sum_ = 0;
    active_ = true;
    submitted_ = cycle_;
    return submitted_;
}

Cycle System::release() const {
    Cycle last = 0;
    for (const auto& p : ports_) last = std::max(last, p.memory.release());
    return last;
}

void System::evaluate_host(SystemEdge& e, bool offered,
                           std::array<unsigned, 4>& destinations) const {
    if (sent_ == length_) return;
    const auto count = std::min<std::size_t>(4, length_ - sent_);
    std::array<unsigned, 4> required{};
    for (unsigned i = 0; i < count; ++i) {
        const auto location = map_word(base_ + 4 * (sent_ + i), config_.block_bytes, config_.vaults);
        destinations[i] = location.vault;
        ++required[location.vault];
        if (location.vault != destinations[0]) e.split = true;
    }
    e.host_ready = true;
    bool fragment_fits = false;
    for (unsigned v = 0; v < ports_.size(); ++v) {
        if (!required[v]) continue;
        if (required[v] > config_.fifo_words - ports_[v].fifo.size()) e.host_ready = false;
        else fragment_fits = true;
    }
    e.asymmetric_stall = offered && !e.host_ready && fragment_fits;
    e.capacity_stall = offered && !e.host_ready;
    e.host_accepted = offered && e.host_ready;
    if (e.host_accepted)
        for (unsigned v = 0; v < ports_.size(); ++v) e.ports[v].enqueued = required[v];
}

void System::commit_return(SystemEdge& e) {
    if (e.rcl_commit) {
        sum_ = checked_sum(sum_, addend_);
        add_due_.reset();
        result_valid_ = pending_ == 0;
    }
    for (unsigned v = 0; v < ports_.size(); ++v) {
        if (!e.ports[v].partial_accepted) continue;
        if (!ports_[v].owes_result || pending_ == 0 || add_due_)
            throw std::logic_error("Unexpected partial result");
        ports_[v].owes_result = false;
        --pending_;
        addend_ = *e.ports[v].mac.result;
        add_due_ = cycle_ + config_.rcl_cycles;
        rotation_ = (v + 1) % config_.vaults;
    }
    if (e.result_accepted) {
        result_valid_ = false;
        active_ = false;
    }
}

SystemEdge System::step(const std::optional<HostGroup>& host, bool result_ready) {
    SystemEdge e;
    e.cycle = cycle_;
    e.ports.resize(ports_.size());
    if (!active_) {
        ++cycle_;
        return e;
    }
    e.submitted = cycle_ == submitted_;
    if (result_valid_) e.result = sum_;
    e.result_accepted = result_valid_ && result_ready;
    e.rcl_busy = add_due_.has_value();
    e.rcl_commit = add_due_ == cycle_;

    // Resolve all channels from pre-edge state, including simultaneous drains.
    std::array<unsigned, 4> destinations{};
    auto next = std::find_if(descriptors_.begin(), descriptors_.end(),
                             [](const auto& d) { return d.has_value(); });
    if (!e.submitted) {
        if (next != descriptors_.end()) e.ports[next - descriptors_.begin()].dispatch = true;
        else evaluate_host(e, host.has_value(), destinations);
    }

    std::array<SupplyEdge, 4> supply{};
    for (unsigned v = 0; v < ports_.size(); ++v) {
        const auto& p = ports_[v];
        auto& out = e.ports[v];
        out.fifo_words = p.fifo.size();
        out.outstanding = p.supply.outstanding();
        out.mac = p.mac.evaluate(cycle_);
        const auto width = config_.supply_only ? 4 : config_.lanes;
        supply[v] = p.supply.evaluate(p.memory.evaluate(cycle_), p.fifo.size(), width,
                                      config_.supply_only || out.mac.ready);
        const auto& s = supply[v];
        out.packed = s.packed;
        out.waiting_host = s.host_empty && !s.packed;
        out.waiting_memory = s.memory_empty && !s.received;
        out.window_full = s.window_full;
        out.issue_stall = s.inputs.address && !s.issued;
        out.response_stall = s.outputs.response && !s.received;
        if (s.issued) out.read = s.inputs.address;
        out.useful_words = s.useful_words;
        out.received = s.received;
        out.reader_done = s.reader_done;
        out.pairs = s.pairs;
        out.accepted = s.accepted;
        out.pairing_done = s.pairing_done;
        if (out.mac.result && !p.owes_result) throw std::logic_error("Stale result");
    }
    if (!add_due_) {
        for (unsigned i = 0; i < ports_.size(); ++i) {
            auto& out = e.ports[(rotation_ + i) % config_.vaults];
            if (out.mac.result) {
                out.partial_accepted = true;
                break;
            }
        }
    }

    // All decisions are fixed. Copy an accepted block before memory frees it.
    commit_return(e);
    for (unsigned v = 0; v < ports_.size(); ++v) {
        auto& p = ports_[v];
        auto& out = e.ports[v];
        const auto& s = supply[v];
        p.supply.commit(s, p.fifo);
        p.memory.commit(cycle_, s.inputs);
        if (s.accepted) delivered_ += s.pairs.size();
        if (!config_.supply_only) p.mac.commit(cycle_, out.mac, s.pairs, out.partial_accepted);
        if (out.mac.last && config_.write_cycles) {
            p.memory.start_write(cycle_, *config_.write_cycles);
            out.write_started = true;
        }
        out.release = p.memory.release();
        if (out.dispatch) {
            p.supply.start(*descriptors_[v]);
            if (!config_.supply_only) {
                p.mac.start(descriptors_[v]->pair_count);
                p.owes_result = true;
            }
            descriptors_[v].reset();
        }
    }
    if (e.host_accepted) {
        const auto count = std::min<std::size_t>(4, length_ - sent_);
        for (unsigned i = 0; i < count; ++i)
            ports_[destinations[i]].fifo.push_back((*host)[i]);
        sent_ += count;
    }
    if (config_.supply_only && delivered_ == length_) {
        e.supply_done = true;
        active_ = false;
    }
    unsigned owners = 0;
    for (const auto& p : ports_) {
        owners += p.owes_result;
        if (p.fifo.size() > config_.fifo_words || (!active_ && (!p.fifo.empty() || p.supply.active())))
            throw std::logic_error("Invalid FIFO or incomplete supply");
    }
    for (const auto& descriptor : descriptors_) owners += descriptor.has_value();
    if (delivered_ > sent_ || sent_ > length_ || (!active_ && delivered_ != length_) ||
        (!config_.supply_only && owners != pending_))
        throw std::logic_error("Invalid work or result count");
    ++cycle_;
    return e;
}

}
