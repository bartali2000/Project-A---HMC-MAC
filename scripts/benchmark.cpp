#include "arithmetic_reference.hpp"
#include "system.hpp"

#include <algorithm>
#include <charconv>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>

using namespace hmc_mac::model;

struct Stats {
    unsigned high = 0, reads = 0, accepted = 0, retired = 0;
    Cycle occupancy = 0, host_wait = 0, memory_wait = 0, window = 0, issue = 0, response = 0;
    Cycle refill = 0, mac_stall = 0, multiply = 0, held = 0, add = 0, arbitration = 0;
    Cycle writes = 0, useful_lanes = 0, outstanding = 0, packing = 0, write_wait = 0;
    unsigned memory_words = 0, group_count = 0, active_width = 0, responses = 0, leading = 0;
    std::optional<Cycle> last_local;
    std::string issues, returns, groups, handoffs, additions;
    std::optional<Cycle> dispatch, first_pair, last_pair, first_result, grant;
};

void record(std::string& edges, Cycle t) {
    if (!edges.empty()) edges += '/';
    edges += std::to_string(t);
}

void sample(Stats& s, const PortEdge& p, Cycle t) {
    s.outstanding += p.outstanding;
    s.memory_words += p.useful_words;
    s.responses += p.received;
    s.packing += p.waiting_host && p.fifo_words;
    s.write_wait += p.issue_stall && t < p.release;
    if (p.mac.last) s.last_local = t;
    if (p.read) record(s.issues, t);
    if (p.received) record(s.returns, t);
    if (p.accepted) record(s.groups, t);
    if (p.mac.handoff) record(s.handoffs, t);
    if (p.mac.retire) record(s.additions, t);
    if (p.dispatch) s.dispatch = t;
    s.high = std::max<unsigned>(s.high, p.fifo_words);
    s.occupancy += p.fifo_words;
    s.host_wait += p.waiting_host;
    s.memory_wait += p.waiting_memory;
    s.window += p.window_full;
    s.issue += p.issue_stall;
    s.response += p.response_stall;
    s.refill += (p.packed || p.received) && p.pairs.empty();
    s.mac_stall += !p.pairs.empty() && !p.accepted;
    s.reads += p.read.has_value();
    if (p.accepted) {
        if (!s.first_pair) s.first_pair = t;
        s.last_pair = t;
        ++s.group_count;
        s.active_width = p.pairs.size();
        s.accepted += p.pairs.size();
    }
    // Include the issue interval [t, t+1) as the first of M busy cycles.
    if (p.mac.multiplying || (p.mac.ready && p.accepted)) {
        ++s.multiply;
        s.useful_lanes += s.active_width;
    }
    s.held += p.mac.held;
    s.add += p.mac.accumulating;
    s.retired += p.mac.retire;
    s.writes += p.write_started;
    if (p.mac.result && !s.first_result) s.first_result = t;
    if (p.partial_accepted) s.grant = t;
    s.arbitration += p.mac.result && !p.partial_accepted;
}

std::string stamp(std::optional<Cycle> edge) {
    return edge ? std::to_string(*edge) : "";
}

unsigned number(const char* arg) {
    unsigned value = 0;
    const auto end = arg + std::char_traits<char>::length(arg);
    const auto parsed = std::from_chars(arg, end, value);
    if (parsed.ec != std::errc{} || parsed.ptr != end) throw std::invalid_argument(arg);
    return value;
}

int main(int argc, char** argv) try {
    if (argc != 16 && argc != 17 && argc != 19)
        throw std::invalid_argument("mode pairs start_byte seed vaults lanes window fifo block latency req_ii resp_ii M A R [write_cycles | off|duration repeats gap]");
    const std::string mode = argv[1];
    if (mode != "supply" && mode != "timed") throw std::invalid_argument("mode");
    const auto n = number(argv[2]), base = number(argv[3]), seed = number(argv[4]);
    if (!n || n > 128 || base > 512 || base % 4) throw std::invalid_argument("workload range");
    Config c;
    c.supply_only = mode == "supply";
    c.vaults = number(argv[5]);
    c.lanes = number(argv[6]);
    c.outstanding = number(argv[7]);
    c.fifo_words = number(argv[8]);
    c.block_bytes = number(argv[9]);
    const auto delay = number(argv[10]), req = number(argv[11]), resp = number(argv[12]);
    if (c.vaults > 4) throw std::invalid_argument("vaults");
    c.memory.assign(c.vaults, MemoryTiming{{}, delay, req, resp});
    c.multiply_cycles = number(argv[13]);
    c.add_cycles = number(argv[14]);
    c.rcl_cycles = number(argv[15]);
    if (argc >= 17 && std::string(argv[16]) != "off") c.write_cycles = number(argv[16]);
    const unsigned repeats = argc == 19 ? number(argv[17]) : 1;
    const unsigned gap = argc == 19 ? number(argv[18]) : 0;
    if (!repeats || gap > 100000) throw std::invalid_argument("invalid repeats or gap");

    std::mt19937 rng(seed);
    Words image(256), host(n);
    for (auto& x : image) x = static_cast<int>(rng() % 65536) - 32768;
    for (auto& x : host) x = static_cast<int>(rng() % 65536) - 32768;
    const Words operands(image.begin() + base / 4, image.begin() + base / 4 + n);
    const auto expected = hmc_mac::dot_product(host, operands);
    System model(c, image);
    // Keep one system alive so spacing and write reservations cross request boundaries.
    for (unsigned request = 0; request < repeats; ++request) {
        if (request) {
            for (unsigned i = 0; i < gap; ++i) model.step({}, true);
        }
        const auto start = model.start(base, n);
        std::vector<Stats> stats(c.vaults);
        std::vector<std::deque<unsigned>> indices(c.vaults);
        for (unsigned i = 0; i < n; ++i) {
            const auto address = base + 4 * i;
            const auto v = (address / c.block_bytes) % c.vaults;
            if (indices[v].empty()) stats[v].leading = address % c.block_bytes / 4;
            indices[v].push_back(i);
        }
        unsigned sent = 0, beats = 0, single = 0, split = 0, stalls = 0;
        Cycle asymmetric = 0, shared_active = 0, initial = 0;
        Cycle adder_stalls = 0, output_stalls = 0;
        std::optional<Cycle> host_first, host_last, final_add, result_valid;
        std::optional<Sum> result;
        std::string host_edges, shared_adds;
        while (model.active()) {
            if (model.cycle() - start >= 100000) throw std::runtime_error("simulation timeout");
            std::optional<HostGroup> offer;
            if (sent < n) {
                offer.emplace();
                std::copy_n(host.begin() + sent, std::min(4u, n - sent), offer->begin());
            }
            const auto e = model.step(offer, true);
            if (e.host_accepted) {
                record(host_edges, e.cycle);
                if (!host_first) host_first = e.cycle;
                host_last = e.cycle;
                sent += std::min(4u, n - sent);
                ++beats;
            }
            asymmetric += e.asymmetric_stall;
            shared_active += e.rcl_busy;
            initial += offer && !e.host_accepted && !e.capacity_stall;
            stalls += offer && !e.host_accepted;
            if (e.capacity_stall) ++(e.split ? split : single);
            if (e.rcl_commit) {
                final_add = e.cycle;
                record(shared_adds, e.cycle);
            }
            if (e.result && !result_valid) result_valid = e.cycle;
            if (e.result_accepted) result = e.result;
            output_stalls += e.result && !e.result_accepted;
            bool add_wait = false;
            for (unsigned v = 0; v < c.vaults; ++v) {
                const auto& p = e.ports[v];
                sample(stats[v], p, e.cycle);
                add_wait |= e.rcl_busy && p.mac.result;
                if (!p.accepted) continue;
                for (const auto& pair : p.pairs) {
                    if (indices[v].empty()) throw std::runtime_error("extra pair");
                    const auto i = indices[v].front();
                    indices[v].pop_front();
                    if (pair.host != host[i] || pair.memory != operands[i])
                        throw std::runtime_error("incorrect operand pair");
                }
            }
            adder_stalls += add_wait;
        }
        for (const auto& pending : indices)
            if (!pending.empty()) throw std::runtime_error("missing pair");
        if (!c.supply_only && result != expected) throw std::runtime_error("incorrect final sum");
        const Cycle end = model.cycle() - 1;
        const Cycle elapsed = end - start;
        const Cycle samples = elapsed + 1;
        const Cycle work = (Cycle(request) + 1) * n;
        const Cycle drain = std::max(end, model.release());
        if (!request) std::cout << "mode,pairs,start_byte,seed,vaults,lanes,sink_width,window,fifo,block_bytes,latency,req_ii,resp_ii,M,A,R,write_cycles,"
                     "submit,host_first,host_last,final_add,result_valid,end,elapsed,write_release,drain_edge,pairs_per_cycle,"
                     "beats,host_words,host_stalls,single_stalls,split_stalls,adder_stalls,output_stalls,validation,"
                     "vault,dispatch,first_pair,last_pair,partial_valid,grant,accepted,retired,read_bytes,write_bytes,"
                     "fifo_high,fifo_mean,host_wait,memory_wait,window_full,issue_stall,response_stall,refill,mac_stall,"
                     "mul_active,mul_held,mul_idle,add_active,add_idle,partial_wait,mul_util,add_util,host_edges,read_edges,response_edges,group_edges,handoff_edges,add_edges,rcl_edges,"
                     "request,repeats,gap,total_pairs,through_response,through_drain,sustained_pairs_per_cycle,drained_pairs_per_cycle,"
                     "host_useful,initial_stalls,asymmetric_stalls,rcl_active,rcl_util,samples,"
                     "groups,useful_lane_cycles,multiplier_stage_utilization,multiplier_lane_utilization,group_fill_efficiency,"
                     "last_local,reads,responses,memory_useful,leading_words,trailing_words,window_util,packing_wait,write_wait,sum\n";
        for (unsigned v = 0; v < c.vaults; ++v) {
            const auto& s = stats[v];
            std::cout << mode << ',' << n << ',' << base << ',' << seed << ',' << c.vaults << ','
                      << c.lanes << ',' << (c.supply_only ? 4 : c.lanes) << ',' << c.outstanding << ','
                      << c.fifo_words << ',' << c.block_bytes << ',' << delay << ',' << req << ',' << resp
                      << ',' << c.multiply_cycles << ',' << c.add_cycles << ',' << c.rcl_cycles << ','
                      << c.write_cycles.value_or(0) << ',' << start << ',' << stamp(host_first) << ','
                      << stamp(host_last) << ',' << stamp(final_add) << ',' << stamp(result_valid) << ','
                      << end << ',' << elapsed << ',' << model.release() << ',' << std::max(end, model.release())
                      << ',' << double(n) / elapsed << ',' << beats << ',' << beats * 4 << ',' << stalls
                      << ',' << single << ',' << split << ',' << adder_stalls << ',' << output_stalls
                      << ',' << (c.supply_only ? "pairs_ok" : "sum_and_pairs_ok") << ',' << v << ','
                      << stamp(s.dispatch) << ',' << stamp(s.first_pair) << ',' << stamp(s.last_pair) << ','
                      << stamp(s.first_result) << ',' << stamp(s.grant) << ',' << s.accepted << ',' << s.retired
                      << ',' << s.reads * c.block_bytes << ',' << s.writes * 32 << ',' << s.high << ','
                      << double(s.occupancy) / samples << ',' << s.host_wait << ',' << s.memory_wait << ','
                      << s.window << ',' << s.issue << ',' << s.response << ',' << s.refill << ',' << s.mac_stall
                      << ',' << s.multiply << ',' << s.held << ',' << samples - s.multiply - s.held
                      << ',' << s.add << ',' << samples - s.add << ',' << s.arbitration
                      << ',' << double(s.multiply) / samples << ',' << double(s.add) / samples << ','
                      << host_edges << ',' << s.issues << ',' << s.returns << ',' << s.groups << ','
                      << s.handoffs << ',' << s.additions << ',' << shared_adds
                      << ',' << request << ',' << repeats << ',' << gap << ',' << work << ',' << end << ',' << drain
                      << ',' << double(work) / end << ',' << double(work) / drain
                      << ',' << sent << ',' << initial << ',' << asymmetric << ',' << shared_active
                      << ',' << double(shared_active) / samples << ',' << samples
                      << ',' << s.group_count << ',' << s.useful_lanes << ',' << double(s.multiply) / samples
                      << ',' << double(s.useful_lanes) / (samples * c.lanes) << ',';
            if (!c.supply_only && s.group_count)
                std::cout << double(s.accepted) / (s.group_count * c.lanes);
            std::cout << ',' << stamp(s.last_local) << ',' << s.reads << ',' << s.responses
                      << ',' << s.accepted << ',' << s.leading
                      << ',' << s.responses * (c.block_bytes / 4) - s.leading - s.accepted
                      << ',' << double(s.outstanding) / (samples * c.outstanding)
                      << ',' << s.packing << ',' << s.write_wait
                      << ',' << (result ? hmc_mac::to_decimal(*result) : "") << '\n';
        }
    }
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
