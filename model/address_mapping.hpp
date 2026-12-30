#pragma once

#include <cstddef>
#include <optional>
#include <vector>

namespace hmc_mac::model {

struct LocalAddress {
    std::size_t vault;
    std::size_t byte_address;
};

struct VaultDescriptor {
    std::size_t local_start;
    std::size_t pair_count;
};

// Pure address calculations. The returned vector is indexed by vault port.
// An empty entry means the vault has no work for this request.
LocalAddress map_word(std::size_t global_byte, std::size_t block_bytes, std::size_t vaults);
std::vector<std::optional<VaultDescriptor>> describe_range(
    std::size_t start, std::size_t pairs, std::size_t block_bytes, std::size_t vaults);

}
