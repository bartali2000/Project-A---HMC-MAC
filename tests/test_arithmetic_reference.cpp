#include "arithmetic_reference.hpp"

#include <iostream>
#include <limits>
#include <stdexcept>

using hmc_mac::dot_product;
using hmc_mac::to_decimal;
using Words = std::vector<std::int32_t>;

void check(bool ok, const char* name) {
    if (!ok) {
        throw std::runtime_error(name);
    }
}

void expect_invalid(const Words& host, const Words& memory) {
    try {
        dot_product(host, memory);
    } catch (const std::invalid_argument&) {
        return;
    }
    throw std::runtime_error("Accepted invalid operand lengths");
}

int main(int argc, char** argv) {
    // The Python oracle sends length followed by interleaved signed word pairs.
    if (argc == 2 && std::string(argv[1]) == "--batch") {
        unsigned length;
        while (std::cin >> length) {
            if (length == 0 || length > 128) return 2;
            Words host(length), memory(length);
            for (unsigned i = 0; i < length; ++i) {
                if (!(std::cin >> host[i] >> memory[i])) return 2;
            }
            std::cout << to_decimal(dot_product(host, memory)) << '\n';
        }
        return std::cin.eof() ? 0 : 2;
    }
    check(dot_product({1,2,3,4}, {2,4,6,8}) == 60, "Figure 1");
    check(dot_product({7}, {6}) == 42, "positive");
    check(dot_product({-7}, {6}) == -42, "negative");
    check(dot_product({-7}, {-6}) == 42, "two negatives");
    check(dot_product(Words(9), Words(9)) == 0, "zeros");
    check(dot_product({-3,5,6}, {2,-4,8}) == 22, "mixed");
    check(dot_product({-7,7}, {5,5}) == 0, "cancellation");
    expect_invalid({}, {});
    expect_invalid({1}, {});
    expect_invalid({1}, {2, 3});
    expect_invalid(Words(129), Words(129));
    check(to_decimal(0) == "0", "decimal zero");
    check(to_decimal(std::numeric_limits<hmc_mac::WideInt>::min()) ==
          "-170141183460469231731687303715884105728", "minimum signed decimal");
}
