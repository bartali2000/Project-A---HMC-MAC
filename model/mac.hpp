#pragma once
#include "supply.hpp"

namespace hmc_mac::model {

using Sum = __int128;
Sum checked_sum(Sum left, Sum right);

struct MacEdge {
    bool ready, multiplying, held, handoff, accumulating, retire, last;
    std::optional<Sum> result;
};

class Mac {
public:
    Mac(unsigned lanes, unsigned multiply_cycles, unsigned add_cycles);
    void start(std::size_t count);
    MacEdge evaluate(Cycle t) const;
    void commit(Cycle t, const MacEdge& edge, const std::vector<OperandPair>& offer,
                bool take_result);

private:
    unsigned lanes_, multiply_cycles_, add_cycles_;
    std::vector<std::int64_t> multiplying_, products_;
    std::size_t index_ = 0, to_issue_ = 0, to_add_ = 0;
    Cycle multiply_due_ = 0, add_due_ = 0;
    Sum sum_ = 0;
    bool valid_ = false;
};

}
