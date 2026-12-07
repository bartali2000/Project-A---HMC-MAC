#include "pairing_vault.hpp"

#include <random>
#include <numeric>
#include <stdexcept>

using namespace hmc_mac::model;

void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

HostGroup host_group(std::size_t first) {
    HostGroup group;
    std::iota(group.begin(), group.end(), 100 + static_cast<int>(first));
    return group;
}

void ten_pair_trace() {
    std::vector<std::int32_t> memory(16);
    std::iota(memory.begin(), memory.end(), -20);
    PairingVault vault(SingleVault(memory, {2, 1, 1}));
    vault.start(0, 10);
    std::size_t sent = 0, received = 0;
    for (int t = 0; t <= 10; ++t) {
        const auto e = vault.step(host_group(sent), t != 3 && t != 6);
        check(e.host_accepted == (t == 0 || t == 5 || t == 8), "host acceptance");
        check(e.reader.accepted == (t == 2 || t == 8), "block acceptance");
        check(e.pairs_accepted == (t == 4 || t == 7 || t == 9), "pair acceptance");
        check(e.finished == (t == 9), "last transfer");
        const auto count = (t == 3 || t == 4 || t == 6 || t == 7) ? 4u : (t == 9 ? 2u : 0u);
        check(e.pairs.size() == count, "visible lane count");
        for (std::size_t i = 0; i < count; ++i) {
            check(e.pairs[i].host == 100 + static_cast<int>(received + i) &&
                  e.pairs[i].memory == memory[received + i], "stable ordered pairs");
        }
        if (t == 8) {
            // Memory has finished; final pairs are still buffered.
            try { vault.start(0, 1); throw std::runtime_error("accepted overlapping request"); }
            catch (const std::logic_error&) {}
        }
        if (e.host_accepted) sent += 4;
        if (e.pairs_accepted) received += count;
    }
    vault.start(32, 1);
    vault.step(host_group(20), true);
    vault.step({}, true);
    auto last = vault.step({}, true);
    check(last.finished && last.pairs.size() == 1 && last.pairs[0].host == 120 &&
          last.pairs[0].memory == memory[8], "fresh second request");
}

// Synthetic 12-byte blocks exercise split groups; physical HMC blocks start at 32 bytes.
void late_host_and_split_groups() {
    std::vector<std::int32_t> memory(129);
    std::iota(memory.begin(), memory.end(), -99);
    PairingVault vault(SingleVault(memory, std::vector<unsigned>(43, 2), 12));
    vault.start(0, 128);
    std::size_t sent = 0, received = 0;
    for (int t = 0; t < 1000; ++t) {
        std::optional<HostGroup> offer;
        if (t >= 10 && sent < 128) offer = host_group(sent);
        const auto e = vault.step(offer, t % 3 != 0);
        if (e.host_accepted) sent += 4;
        if (e.pairs_accepted) {
            for (auto pair : e.pairs) {
                check(received < 128 && pair.memory == memory[received] &&
                      pair.host == 100 + static_cast<int>(received), "split group");
                ++received;
            }
        }
        if (e.finished) {
            check(received == 128 && sent == 128, "full request");
            return;
        }
    }
    throw std::runtime_error("Pipeline failed to finish");
}

void all_lengths_with_stalls() {
    std::mt19937 rng(20261207);
    for (unsigned length = 1; length <= 128; ++length) {
        const unsigned base = 8 * (length % 4);
        std::vector<std::int32_t> memory(base + 128);
        std::iota(memory.begin(), memory.end(), -256);
        std::vector<unsigned> delays((length + 7) / 8);
        for (auto& delay : delays) delay = 1 + rng() % 8;
        PairingVault vault(SingleVault(memory, delays));
        vault.start(base * 4, length);
        unsigned sent = 0, received = 0;
        std::optional<HostGroup> offer;
        std::size_t stalled_count = 0;
        for (int t = 0; t < 4000; ++t) {
            if (!offer && sent < length && rng() % 3 == 0) offer = host_group(sent);
            const bool ready = t > 40 && rng() % 3 == 0;
            const auto edge = vault.step(offer, ready);
            if (edge.host_accepted) {
                check(offer.has_value(), "accepted absent host");
                sent += 4;
                offer.reset();
            }
            if (stalled_count) check(edge.pairs.size() == stalled_count, "stalled width");
            check(edge.pairs.size() <= 4 && received + edge.pairs.size() <= length,
                  "padding or excess pairs");
            for (std::size_t i = 0; i < edge.pairs.size(); ++i) {
                check(edge.pairs[i].host == 100 + static_cast<int>(received + i) &&
                      edge.pairs[i].memory == memory[base + received + i], "ordered payload");
            }
            check(edge.pairs_accepted == (ready && !edge.pairs.empty()), "pair handshake");
            stalled_count = ready ? 0 : edge.pairs.size();
            if (edge.pairs_accepted) received += edge.pairs.size();
            check(edge.finished == (received == length), "completion edge");
            if (edge.finished) break;
        }
        check(received == length && sent == 4 * ((length + 3) / 4), "missing transfer");
        const auto idle = vault.step(host_group(0), true);
        check(!idle.finished && idle.pairs.empty() && !idle.host_accepted, "idle after finish");
    }
}

int main() {
    all_lengths_with_stalls();
    ten_pair_trace();
    late_host_and_split_groups();
}
