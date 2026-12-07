#include "arithmetic_reference.hpp"

#include <algorithm>
#include <stdexcept>

namespace hmc_mac {
WideInt dot_product(const std::vector<std::int32_t>& host,
                    const std::vector<std::int32_t>& memory) {
    if (host.size() != memory.size()) {
        throw std::invalid_argument("Operand vector lengths must match");
    }
    if (host.empty() || host.size() > 128) {
        throw std::invalid_argument("Expected between 1 and 128 operand pairs");
    }
    WideInt sum = 0;
    for (std::size_t i = 0; i < host.size(); ++i) {
        sum += static_cast<WideInt>(host[i]) * static_cast<WideInt>(memory[i]);
    }
    return sum;
}

std::string to_decimal(WideInt value) {
    // Unsigned subtraction also handles the most negative signed value.
    auto magnitude = static_cast<unsigned __int128>(value);
    if (value < 0) {
        magnitude = 0 - magnitude;
    }
    std::string digits;
    do {
        digits.push_back(static_cast<char>('0' + magnitude % 10));
        magnitude /= 10;
    } while (magnitude != 0);
    if (value < 0) {
        digits.push_back('-');
    }
    std::reverse(digits.begin(), digits.end());
    return digits;
}
}
