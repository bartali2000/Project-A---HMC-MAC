#include "address_mapping.hpp"

#include <limits>
#include <stdexcept>

using namespace hmc_mac::model;

void check(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

// Build local images independently by dealing successive full blocks to ports.
// The value stored at each address is its global word number.
void check_layout(unsigned vaults, unsigned bytes) {
    const unsigned words = bytes / 4;
    std::vector<std::vector<unsigned>> images(vaults);
    unsigned port = 0;
    for (unsigned base = 0; base < 2 * vaults * words + 128; base += words) {
        for (unsigned i = 0; i < words; ++i) images[port].push_back(base + i);
        port = (port + 1) % vaults;
    }
    for (unsigned start = 0; start < 2 * vaults * words; ++start) {
        for (unsigned length = 1; length <= 128; ++length) {
            const auto descriptors = describe_range(start * 4, length, bytes, vaults);
            unsigned total = 0;
            for (unsigned v = 0; v < vaults; ++v) {
                if (!descriptors.at(v)) continue;
                const auto d = *descriptors[v];
                check(d.pair_count > 0 && d.local_start % 4 == 0, "invalid descriptor");
                for (unsigned i = 0; i < d.pair_count; ++i) {
                    const auto index = d.local_start / 4 + i;
                    const auto global = images[v].at(index);
                    check(start <= global && global < start + length, "outside requested range");
                    const auto address = map_word(global * 4, bytes, vaults);
                    check(address.vault == v && address.byte_address == index * 4, "wrong port or offset");
                    ++total;
                }
            }
            check(total == length, "missing or extra words");
        }
    }
}

int main() {
    const auto example = describe_range(24, 10, 32, 4);
    check(example[0] && example[0]->local_start == 24 && example[0]->pair_count == 2, "vault 0");
    check(example[1] && example[1]->local_start == 0 && example[1]->pair_count == 8, "vault 1");
    check(!example[2] && !example[3], "inactive vaults");
    for (unsigned vaults : {1, 2, 4}) {
        for (unsigned bytes : {32, 64, 128, 256}) check_layout(vaults, bytes);
    }
    const auto last_word = std::numeric_limits<std::size_t>::max() - 3;
    const auto last = describe_range(last_word, 1, 32, 1);
    check(last[0] && last[0]->local_start == last_word, "last address");
    try {
        describe_range(last_word, 2, 32, 1);
        throw std::runtime_error("address overflow accepted");
    } catch (const std::overflow_error&) {}
    try {
        describe_range(2, 1, 32, 4);
        throw std::runtime_error("misaligned address accepted");
    } catch (const std::invalid_argument&) {}
}
