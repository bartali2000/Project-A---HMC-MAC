#include "single_vault.hpp"

#include <numeric>
#include <stdexcept>

using namespace hmc_mac::model;

void check(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}

void two_block_trace() {
    std::vector<std::int32_t> memory(32);
    std::iota(memory.begin(), memory.end(), -16);
    SingleVault vault(memory, {2, 1, 1});
    vault.start(32, 10);
    for (unsigned cycle = 0; cycle < 9; ++cycle) {
        const auto e = vault.step(cycle != 2 && cycle != 3 && cycle != 6);
        check(e.cycle == cycle, "clock");
        check(e.read_address.has_value() == (cycle == 0 || cycle == 5), "read edge");
        if (e.read_address) check(*e.read_address == (cycle == 0 ? 32u : 64u), "address");
        const bool first = cycle >= 2 && cycle <= 4;
        const bool second = cycle == 6 || cycle == 7;
        check(e.response.has_value() == (first || second), "response edge");
        if (e.response) {
            const auto index = first ? 8 : 16;
            check(e.response->byte_address == (first ? 32u : 64u), "response address");
            check(e.response->valid_words == (first ? 8u : 2u), "valid lanes");
            check(e.response->words == std::vector<std::int32_t>(
                      memory.begin() + index, memory.begin() + index + 8), "stable block data");
        }
        check(e.accepted == (cycle == 4 || cycle == 7), "accept edge");
        check(e.finished == (cycle == 7), "completion edge");
    }
    vault.start(0, 1);
    check(vault.step(true).read_address == 0, "restart");
    auto last = vault.step(true);
    check(last.finished && last.response->valid_words == 1, "single word");
}

void full_request() {
    SingleVault vault(std::vector<std::int32_t>(128), std::vector<unsigned>(32, 1), 16);
    vault.start(0, 128);
    for (unsigned i = 0; i < 32; ++i) {
        check(vault.step(true).read_address == i * 16, "configured stride");
        const auto e = vault.step(true);
        check(e.accepted && e.response->valid_words == 4 && e.finished == (i == 31),
              "128-pair request");
    }
}

int main() {
    two_block_trace();
    full_request();
}
