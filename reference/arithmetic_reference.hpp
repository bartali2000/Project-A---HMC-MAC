#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace hmc_mac {
using WideInt = __int128;

// Throws std::invalid_argument unless both vectors have the same length in [1, 128].
WideInt dot_product(const std::vector<std::int32_t>& host,
                    const std::vector<std::int32_t>& memory);
std::string to_decimal(WideInt value);
}
