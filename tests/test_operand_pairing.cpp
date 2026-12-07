#include "pairing_vault.hpp"

#include <algorithm>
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

// Three words per block forces a host group to span memory responses.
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

int main() {
    ten_pair_trace();
    late_host_and_split_groups();
}
