#include "address_mapping.hpp"

#include <algorithm>
#include <cstdint>
#include <limits>
#include <stdexcept>

namespace hmc_mac::model {

constexpr std::size_t word_bytes = sizeof(std::int32_t);

LocalAddress map_word(std::size_t global_byte, std::size_t block_bytes, std::size_t vaults) {
    if (vaults != 1 && vaults != 2 && vaults != 4) {
        throw std::invalid_argument("Expected one, two or four vaults");
    }
    if (block_bytes == 0 || block_bytes % word_bytes || global_byte % word_bytes) {
        throw std::invalid_argument("Block and address must use whole words");
    }
    const auto block = global_byte / block_bytes;
    const auto offset = global_byte % block_bytes;
    return {block % vaults, (block / vaults) * block_bytes + offset};
}

std::vector<std::optional<VaultDescriptor>> describe_range(
    std::size_t start, std::size_t pairs, std::size_t block_bytes, std::size_t vaults) {
    if (pairs == 0 || pairs > 128) {
        throw std::invalid_argument("Expected 1 to 128 pairs");
    }
    if (start > std::numeric_limits<std::size_t>::max() - (pairs * word_bytes - 1)) {
        throw std::overflow_error("Request exceeds the byte address range");
    }
    auto local = map_word(start, block_bytes, vaults);
    std::vector<std::optional<VaultDescriptor>> descriptors(vaults);
    // Each return to a vault continues at its next local block.
    while (pairs > 0) {
        const auto available = (block_bytes - start % block_bytes) / word_bytes;
        const auto count = std::min(available, pairs);
        auto& descriptor = descriptors[local.vault];
        if (!descriptor) descriptor = VaultDescriptor{local.byte_address, 0};
        descriptor->pair_count += count;
        pairs -= count;
        if (pairs == 0) break;
        start += count * word_bytes;
        local = map_word(start, block_bytes, vaults);
    }
    return descriptors;
}

}
