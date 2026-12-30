#include "system.hpp"
#include "arithmetic_reference.hpp"
#include <algorithm>
#include <iostream>

// Same input protocol as the independent reference driver.
int main() {
    using namespace hmc_mac::model;
    Config c;
    c.memory.assign(4, MemoryTiming{{}, 3});
    unsigned n;
    while (std::cin >> n) {
        if (!n || n > 128) return 2;
        Words host(n), memory(136);
        for (unsigned i = 0; i < n; ++i)
            if (!(std::cin >> host[i] >> memory[7 + i])) return 2;
        System system(c, memory);
        system.start(28, n);
        unsigned sent = 0;
        while (system.active()) {
            if (system.cycle() > 5000) return 3;
            std::optional<HostGroup> beat;
            const auto count = std::min(4u, n - sent);
            if (count) {
                beat.emplace();
                std::copy_n(host.begin() + sent, count, beat->begin());
            }
            auto e = system.step(beat, true);
            if (e.host_accepted) sent += count;
            if (e.result_accepted) std::cout << hmc_mac::to_decimal(*e.result) << '\n';
        }
    }
    return std::cin.eof() ? 0 : 2;
}
