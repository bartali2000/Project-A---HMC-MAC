#include "system.hpp"
#include "arithmetic_reference.hpp"
#include <random>
#include <iostream>
#include <limits>
#include <string>
#include <algorithm>
#include "mac.hpp"
#include "supply.hpp"
#include <numeric>
#include <stdexcept>

using namespace hmc_mac::model;

void check(bool ok, const char* reason) {
    if (!ok) throw std::runtime_error(reason);
}

void window_trace() {
    Words image(32);
    std::iota(image.begin(), image.end(), -10);
    WindowMemory memory(image, {{5, 1, 1}}, 32, 2);
    Supply supply(32, 2);
    supply.start({24, 13});
    std::deque<std::int32_t> fifo(13, 7);
    unsigned seen = 0;
    for (Cycle t = 0; t < 40; ++t) {
        auto e = supply.evaluate(memory.evaluate(t), fifo.size(), 4, t >= 15);
        check(e.issued == (t == 0 || t == 1 || t == 6), "window issue");
        if (t >= 2 && t < 5) check(!e.outputs.response, "younger read bypassed head");
        if (t >= 6 && t <= 15)
            check(e.outputs.response && e.outputs.response->front() == -2, "held block");
        if (e.accepted) for (auto pair : e.pairs)
            check(pair.memory == image.at(6 + seen++), "offset or padding");
        supply.commit(e, fifo);
        memory.commit(t, e.inputs);
        check(supply.outstanding() <= 2, "window overflow");
    }
    check(seen == 13 && !supply.active() && !supply.outstanding(), "drain");
    WindowMemory simultaneous(image, {{1, 1}}, 32, 2);
    simultaneous.commit(0, {0, true});
    auto wires = simultaneous.evaluate(1);
    check(wires.request_ready && wires.response, "simultaneous channels");
    simultaneous.commit(1, {32, true});
    auto next = simultaneous.evaluate(2);
    check(next.response && next.response->front() == -2, "simultaneous transfers");
}

void mac_trace() {
    Mac mac(4, 3, 1);
    mac.start(8);
    for (Cycle t = 0; t <= 20; ++t) {
        auto e = mac.evaluate(t);
        check(e.ready == (t == 0 || t == 4), "multiplier input timing");
        check(e.handoff == (t == 3 || t == 8), "handoff edge");
        check(e.held == (t == 7), "blocked completed product");
        check(e.retire == ((t >= 4 && t <= 7) || (t >= 9 && t <= 12)), "add commit");
        check(e.last == (t == 12), "last addition");
        check(e.result.has_value() == (t >= 13 && t <= 19), "result hold");
        if (e.result) check(*e.result == -48, "signed sum");
        mac.commit(t, e, std::vector<OperandPair>(4, {-2, 3}), t == 19);
    }
    mac.start(1);
    for (Cycle t = 21; t <= 27; ++t) {
        auto e = mac.evaluate(t);
        if (t == 26) check(e.result == 42, "new accumulator");
        mac.commit(t, e, {{6, 7}}, true);
    }
}

void local_compute() {
    Words image(136, INT32_MIN);
    for (unsigned width : {1, 2, 4}) {
        WindowMemory memory(image, {{}, 3}, 32, 4);
        Supply supply(32, 4);
        Mac mac(width, 2, 3);
        supply.start({4, 128});
        mac.start(128);
        std::deque<std::int32_t> fifo(128, INT32_MIN);
        unsigned retired = 0;
        for (Cycle t = 0; t < 2000; ++t) {
            auto m = mac.evaluate(t);
            auto e = supply.evaluate(memory.evaluate(t), fifo.size(), width, m.ready);
            if (e.pairing_done) check(!m.result && retired < 128, "premature result");
            retired += m.retire;
            if (m.result) {
                check(retired == 128 && *m.result == (Sum{1} << 69), "wide result");
                break;
            }
            mac.commit(t, m, e.pairs, false);
            supply.commit(e, fifo);
            memory.commit(t, e.inputs);
            check(t < 1999, "local timeout");
        }
    }
}

Config profile(unsigned vaults) {
    Config c;
    c.vaults = vaults;
    c.memory.assign(vaults, MemoryTiming{{}, 3});
    return c;
}

struct Coverage {
    bool split_stall = false, local_progress = false, reversed = false;
    bool simultaneous = false, concurrent = false;
};

Coverage coverage;

void run_case(System& model, const Config& c, const Words& image, unsigned first,
              const Words& host, std::mt19937& rng) {
    const Words memory(image.begin() + first, image.begin() + first + host.size());
    const auto expected = hmc_mac::dot_product(host, memory);
    const auto start = model.start(first * 4, host.size());
    std::vector<std::deque<unsigned>> expected_indices(c.vaults);
    for (unsigned i = 0; i < host.size(); ++i)
        expected_indices[((first + i) / (c.block_bytes / 4)) % c.vaults].push_back(i);
    std::vector<unsigned> dispatched(c.vaults), returns(c.vaults), writes(c.vaults), retired(c.vaults);
    std::vector<unsigned> counts;
    for (const auto& indices : expected_indices) counts.push_back(indices.size());
    unsigned sent = 0, result_stalls = 0, last_port = 0;
    std::optional<HostGroup> offer;
    std::optional<Cycle> last_return;
    const auto hold = 1 + rng() % 30;
    std::vector<std::vector<OperandPair>> stalled(c.vaults);
    std::string recent;
    try {
        for (unsigned step = 0; step < 5000; ++step) {
            if (sent < host.size() && !offer && (step % 8 == 7 || rng() % 4)) {
                offer.emplace();
                offer->fill(INT32_MIN);
                std::copy_n(host.begin() + sent, std::min<std::size_t>(4, host.size() - sent), offer->begin());
            }
            auto e = model.step(offer, result_stalls >= hold);
            recent += " t=" + std::to_string(e.cycle) + " sent=" + std::to_string(sent) +
                      " valid=" + std::to_string(e.result.has_value());
            if (recent.size() > 500) recent.erase(0, recent.size() - 500);
            check(e.cycle == start + step, "clock discontinuity");
            if (e.capacity_stall && e.split) {
                std::vector<unsigned> needed(c.vaults);
                for (unsigned i = sent; i < std::min<std::size_t>(sent + 4, host.size()); ++i)
                    ++needed[((first + i) / (c.block_bytes / 4)) % c.vaults];
                unsigned blocked = 0, free = 0;
                for (unsigned v = 0; v < c.vaults; ++v) {
                    if (!needed[v]) continue;
                    if (e.ports[v].fifo_words + needed[v] > c.fifo_words) ++blocked;
                    else ++free;
                }
                check(e.asymmetric_stall == bool(blocked && free), "split accounting");
                coverage.split_stall |= blocked && free;
            }
            unsigned grants = 0, valid = 0, enqueued = 0, dispatches = 0, busy = 0;
            for (unsigned v = 0; v < c.vaults; ++v) {
                const auto& p = e.ports[v];
                if (!stalled[v].empty()) {
                    check(stalled[v].size() == p.pairs.size(), "stalled pair width");
                    for (std::size_t i = 0; i < p.pairs.size(); ++i)
                        check(stalled[v][i].host == p.pairs[i].host &&
                              stalled[v][i].memory == p.pairs[i].memory, "stalled pair value");
                }
                if (p.accepted) stalled[v].clear();
                else stalled[v] = p.pairs;
                busy += p.outstanding != 0;
                dispatched[v] += p.dispatch;
                dispatches += p.dispatch;
                enqueued += p.enqueued;
                check(p.fifo_words + p.enqueued <= c.fifo_words, "pre-edge capacity");
                check(p.outstanding <= c.outstanding, "outstanding bound");
                if (e.capacity_stall && p.packed) coverage.local_progress = true;
                if (p.accepted) {
                    for (auto pair : p.pairs) {
                        auto& indices = expected_indices[v];
                        check(!indices.empty(), "duplicate pair");
                        const auto i = indices.front();
                        indices.pop_front();
                        check(pair.host == host[i] && pair.memory == memory[i], "pair order");
                    }
                }
                check(p.pairs.size() <= (c.supply_only ? 4 : c.lanes), "width");
                retired[v] += p.mac.retire;
                check(retired[v] <= counts[v] - expected_indices[v].size(), "early retirement");
                valid += p.mac.result.has_value();
                writes[v] += p.write_started;
                if (p.partial_accepted) {
                    if (last_return) {
                        check(e.cycle > *last_return + c.rcl_cycles, "RCL slot reused early");
                        if (v < last_port) coverage.reversed = true;
                    }
                    last_port = v;
                    last_return = e.cycle;
                    ++grants;
                    check(++returns[v] == 1 && retired[v] == counts[v], "duplicate or early result");
                }
            }
            coverage.concurrent |= busy > 1;
            coverage.simultaneous |= valid > 1;
            check(dispatches <= 1 && grants == unsigned(valid && !e.rcl_busy), "shared port");
            if (e.host_accepted) {
                check(offer && enqueued == std::min<std::size_t>(4, host.size() - sent), "beat count");
                sent += enqueued;
                offer.reset();
            } else check(!enqueued, "partial beat");
            if (e.result) {
                check(last_return && e.cycle > *last_return + c.rcl_cycles, "premature final response");
                check(*e.result == expected, "oracle mismatch");
                ++result_stalls;
            } else check(!result_stalls, "result disappeared");
            if (e.result_accepted || e.supply_done) {
                check(e.supply_done == c.supply_only && sent == host.size(), "done mode");
                for (unsigned v = 0; v < c.vaults; ++v) {
                    check(expected_indices[v].empty() && dispatched[v] == unsigned(counts[v] > 0),
                          "missing pair or descriptor");
                    check(returns[v] == unsigned(counts[v] && !c.supply_only), "result count");
                    check(writes[v] == unsigned(counts[v] && c.write_cycles), "write count");
                }
                return;
            }
        }
        throw std::runtime_error("bounded environment timeout");
    } catch (...) {
        std::cerr << "start=" << start << " word=" << first << " length=" << host.size()
                  << " V/L/W/F/B/M/A/R/write=" << c.vaults << '/' << c.lanes << '/' << c.outstanding
                  << '/' << c.fifo_words << '/' << c.block_bytes << '/' << c.multiply_cycles << '/'
                  << c.add_cycles << '/' << c.rcl_cycles << '/' << c.write_cycles.value_or(0)
                  << " supply=" << c.supply_only << " hold=" << hold;
        for (const auto& port : c.memory)
            std::cerr << " service=" << port.latency << '/' << port.request_ii << '/' << port.response_ii;
        std::cerr << recent << '\n';
        throw;
    }
}

void system_cases() {
    std::mt19937 rng(20261230);
    Words image(256);
    for (auto& x : image) x = static_cast<int>(rng() % 20001) - 10000;
    for (unsigned vaults : {1, 2, 4}) {
        for (unsigned offset = 0; offset < 8; ++offset) {
            auto c = profile(vaults);
            c.fifo_words = 7 + offset % 2;
            c.outstanding = 1u << (offset % 3);
            c.lanes = 1u << ((offset / 2) % 3);
            c.rcl_cycles = 1 + offset % 3;
            c.add_cycles = 1 + offset % 2;
            for (unsigned v = 0; v < vaults; ++v)
                c.memory[v] = {{}, v == 0 ? 15u : 2u, 1 + v, 2};
            System model(c, image);
            for (unsigned n = 1; n <= 128; ++n) {
                Words host(n);
                for (auto& x : host) x = static_cast<int>(rng() % 20001) - 10000;
                run_case(model, c, image, offset + (n % 4) * 8, host, rng);
            }
        }
    }
    for (unsigned bytes : {32, 64, 128, 256}) {
        auto c = profile(4);
        c.block_bytes = bytes;
        for (auto& timing : c.memory) {
            timing.latency = 0;
            for (int i = 0; i < 100; ++i) timing.delays.push_back(1 + rng() % 20);
        }
        for (bool supply_only : {false, true}) {
            c.supply_only = supply_only;
            System model(c, image);
            run_case(model, c, image, 7, Words(128, INT32_MAX), rng);
        }
    }
    check(coverage.concurrent && coverage.reversed && coverage.simultaneous, "vault overlap and order");
    check(coverage.split_stall && coverage.local_progress, "split capacity and concurrent drain");
}

void write_trace() {
    auto c = profile(2);
    c.write_cycles = 30;
    Words image(16, INT32_MIN);
    System model(c, image);
    auto baseline = c;
    baseline.write_cycles.reset();
    System off(baseline, image);
    Cycle release = 0;
    for (int request = 0; request < 2; ++request) {
        model.start(0, 1);
        off.start(0, 1);
        unsigned writes = 0;
        bool blocked = false;
        for (int t = 0; t < 100; ++t) {
            const HostGroup group{INT32_MIN, 0, 0, 0};
            auto e = model.step(group, true);
            auto ref = off.step(group, true);
            const auto& p = e.ports[0];
            check(!e.ports[1].write_started, "inactive write");
            if (request == 0) check(e.result == ref.result, "write delayed first result");
            if (request == 1 && e.cycle < release) {
                check(!p.read, "read during write");
                blocked |= p.issue_stall;
            }
            if (p.write_started) {
                ++writes;
                check(p.mac.last && p.release == e.cycle + 30, "write timing");
            }
            if (e.result_accepted) {
                check(*e.result == (Sum{1} << 62) && writes == 1, "write result");
                check(!request || blocked, "missing contention");
                release = model.release();
                check(release > e.cycle && off.release() == 0, "independent release");
                break;
            }
            check(t != 99, "write timeout");
        }
    }
    check(!model.idle(), "response preceded release");
    for (int i = 0; i < 30 && !model.idle(); ++i) model.step({}, true);
    check(model.idle() && model.cycle() == release, "drain edge");
    check(model.image(0) == Words(8, INT32_MIN), "memory mutation");
}

void invalid_inputs() {
    auto c = profile(1);
    c.memory[0] = {{2}};
    System m(c, Words(16));
    try { m.start(4, 8); throw std::runtime_error("short script"); }
    catch (const std::out_of_range&) {}
    try { m.start(64, 1); throw std::runtime_error("missing block"); }
    catch (const std::out_of_range&) {}
    check(m.start(0, 1) == 0, "failure mutated clock");
    try { m.start(0, 1); throw std::runtime_error("overlap"); }
    catch (const std::logic_error&) {}
    for (int t = 0; t < 50 && m.active(); ++t) m.step(HostGroup{}, true);
    check(!m.active(), "request corrupted");
    try { m.start(0, 1); throw std::runtime_error("exhausted script"); }
    catch (const std::out_of_range&) {}
    for (auto field : {&Config::multiply_cycles, &Config::add_cycles, &Config::rcl_cycles}) {
        auto bad = c;
        bad.*field = 0;
        try { System invalid(bad, {}); throw std::runtime_error("zero compute delay"); }
        catch (const std::invalid_argument&) {}
    }
    for (MemoryTiming bad : {MemoryTiming{}, MemoryTiming{{0}}, MemoryTiming{{1}, 2},
                             MemoryTiming{{}, 2, 0}, MemoryTiming{{}, 2, 1, 0}}) {
        try { WindowMemory invalid({}, bad, 32, 1); throw std::runtime_error("invalid timing"); }
        catch (const std::invalid_argument&) {}
    }
    for (auto field : {&Config::vaults, &Config::lanes, &Config::outstanding,
                       &Config::block_bytes, &Config::fifo_words}) {
        auto bad = c;
        bad.*field = 3;
        try { System invalid(bad, {}); throw std::runtime_error("invalid configuration"); }
        catch (const std::invalid_argument&) {}
    }
}

void signed_and_service_cases() {
    std::mt19937 rng(20261230);
    for (bool scripted : {false, true}) {
        auto c = profile(4);
        c.write_cycles = 75;
        if (scripted) {
            for (auto& timing : c.memory) timing = {std::vector<unsigned>(64, 2)};
        }
        Words image(128, INT32_MIN);
        System model(c, image);
        run_case(model, c, image, 0, Words(128, INT32_MIN), rng);
        run_case(model, c, image, 0, Words(128, INT32_MAX), rng);
        run_case(model, c, image, 7, {INT32_MAX, -INT32_MAX}, rng);
        run_case(model, c, image, 0, Words(128, 0), rng);
        for (unsigned v = 0; v < 4; ++v)
            check(model.image(v) == Words(32, INT32_MIN), "write changed signed data");
    }
}

// Force all four results to become valid together. The last accepted port
// from a preceding one-word request is 1, so the rotated order begins at 2.
void arbitration_trace() {
    auto c = profile(4);
    for (unsigned v = 0; v < 4; ++v) c.memory[v].latency = 40 - v;
    System model(c, Words(32, 1));
    model.start(32, 1);
    for (int i = 0; i < 100 && model.active(); ++i) model.step(HostGroup{}, true);
    model.start(0, 32);
    unsigned grants = 0;
    for (int i = 0; i < 200 && model.active(); ++i) {
        auto e = model.step(HostGroup{1, 1, 1, 1}, true);
        for (unsigned v = 0; v < 4; ++v) {
            if (e.ports[v].mac.result) check(*e.ports[v].mac.result == 8, "stable partial");
            if (!e.ports[v].partial_accepted) continue;
            if (!grants) for (auto& p : e.ports) check(p.mac.result.has_value(), "joint eligibility");
            check(v == (grants + 2) % 4, "round-robin order");
            ++grants;
        }
        if (e.result_accepted) check(e.result == 32, "final sum");
    }
    check(!model.active() && grants == 4, "round-robin completion");
}

void boundary_cases() {
    Supply supply(32, 2);
    try {
        supply.start({std::numeric_limits<std::size_t>::max() - 3, 2});
        throw std::runtime_error("wrapping range");
    } catch (const std::overflow_error&) {}
    supply.start({0, 1});
    std::deque<std::int32_t> fifo{1};
    WindowMemory memory(Words(8, 42), {{}, 1}, 32, 2);
    Words short_block(7);
    try {
        supply.evaluate({true, &short_block}, 1, 4, true);
        throw std::runtime_error("incomplete response");
    } catch (const std::invalid_argument&) {}
    for (unsigned width : {0, 5}) {
        try {
            supply.evaluate(memory.evaluate(0), 1, width, true);
            throw std::runtime_error("bad sink width");
        } catch (const std::invalid_argument&) {}
    }
    auto issue = supply.evaluate(memory.evaluate(0), 1, 4, true);
    supply.commit(issue, fifo);
    memory.commit(0, issue.inputs);
    auto response = supply.evaluate(memory.evaluate(1), 0, 4, true);
    check(response.received && response.pairs.empty(), "response bypass");
    memory.commit(1, response.inputs);
    supply.commit(response, fifo);
    check(response.outputs.response->at(0) == 42, "expired response");
    for (unsigned f = 0; f < 7; ++f) {
        auto c = profile(1);
        c.fifo_words = f;
        try { System bad(c, {}); throw std::runtime_error("short FIFO"); }
        catch (const std::invalid_argument&) {}
    }
    for (auto x : {Sum{1} << 71, std::numeric_limits<Sum>::max()}) {
        try { checked_sum(x, 1); throw std::runtime_error("wide input accepted"); }
        catch (const std::overflow_error&) {}
    }
}

void independent_writes() {
    auto c = profile(2);
    c.write_cycles = 50;
    System model(c, Words(16, 1));
    model.start(0, 1);
    for (int i = 0; i < 100 && model.active(); ++i) model.step(HostGroup{1}, true);
    check(!model.active() && !model.idle(), "expected outstanding write");
    const auto release = model.release();
    model.start(28, 2);
    bool progressed = false, resumed = false, done = false;
    for (int i = 0; i < 150 && model.active(); ++i) {
        const auto e = model.step(HostGroup{1, 2}, true);
        if (e.cycle < release) {
            check(!e.ports[0].read, "occupied port issued");
            progressed |= e.ports[0].issue_stall && e.ports[1].read.has_value();
        }
        if (e.cycle == release) resumed = e.ports[0].read.has_value();
        if (e.result_accepted) done = e.result == 3;
    }
    check(progressed && resumed && done, "independent write release");
    for (unsigned i = 0; i < 60; ++i) model.step({}, true);
    check(model.idle() && model.release() < model.cycle(), "historical release is not busy");
}

void randomized() {
    for (unsigned seed = 30100; seed < 30228; ++seed) {
        std::mt19937 rng(seed);
        auto c = profile(1u << (rng() % 3));
        c.lanes = 1u << (rng() % 3);
        c.outstanding = 1u << (rng() % 3);
        c.block_bytes = 32u << (rng() % 4);
        c.fifo_words = 7 + rng() % 2;
        c.multiply_cycles = 1 + rng() % 7;
        c.add_cycles = 1 + rng() % 4;
        c.rcl_cycles = 1 + rng() % 5;
        if (seed % 2) c.write_cycles = 50;
        for (auto& port : c.memory) {
            port.latency = 1 + rng() % 35;
            port.request_ii = 1 + rng() % 5;
            port.response_ii = 1 + rng() % 5;
        }
        Words image(512);
        for (auto& x : image) x = int(rng() % 100001) - 50000;
        System model(c, image);
        for (unsigned i = 0; i < 3; ++i) {
            Words host(1 + rng() % 128);
            for (auto& x : host) x = int(rng() % 100001) - 50000;
            const unsigned offset = rng() % 256;
            try { run_case(model, c, image, offset, host, rng); }
            catch (...) {
                std::cerr << "seed=" << seed << " request=" << i << '\n';
                throw;
            }
        }
    }
}

int main() {
    independent_writes();
    boundary_cases();
    randomized();
    arbitration_trace();
    signed_and_service_cases();
    window_trace();
    mac_trace();
    local_compute();
    system_cases();
    write_trace();
    invalid_inputs();
}
