#include "mac.hpp"
#include <stdexcept>

namespace hmc_mac::model {

Sum checked_sum(Sum left, Sum right) {
    // Inputs are a signed product or a partial sum of at most 128 products.
    constexpr Sum limit = Sum{1} << 71;
    if (left < -limit || left >= limit || right < -limit || right >= limit)
        throw std::overflow_error("Operand outside signed 72 bits");
    const Sum value = left + right;
    if (value < -limit || value >= limit) throw std::overflow_error("Signed 72-bit overflow");
    return value;
}

Mac::Mac(unsigned lanes, unsigned multiply_cycles, unsigned add_cycles)
    : lanes_(lanes), multiply_cycles_(multiply_cycles), add_cycles_(add_cycles) {
    if ((lanes != 1 && lanes != 2 && lanes != 4) || !multiply_cycles || !add_cycles)
        throw std::invalid_argument("Invalid MAC width or latency");
}

void Mac::start(std::size_t count) {
    if (valid_ || to_add_) throw std::logic_error("MAC busy");
    if (!count || count > 128) throw std::invalid_argument("Invalid MAC length");
    to_issue_ = to_add_ = count;
    sum_ = 0;
}

MacEdge Mac::evaluate(Cycle t) const {
    const bool busy = !multiplying_.empty();
    const bool complete = busy && t >= multiply_due_;
    const bool adding = !products_.empty();
    const bool retire = adding && t >= add_due_;
    return {to_issue_ && !busy, busy && !complete, complete && adding,
            complete && !adding, adding, retire, retire && to_add_ == 1,
            valid_ ? std::optional<Sum>(sum_) : std::nullopt};
}

void Mac::commit(Cycle t, const MacEdge& e, const std::vector<OperandPair>& offer,
                 bool take_result) {
    if (e.result && take_result) valid_ = false;
    if (e.ready && !offer.empty()) {
        if (offer.size() > lanes_ || offer.size() > to_issue_)
            throw std::logic_error("Too many MAC lanes");
        for (auto pair : offer)
            multiplying_.push_back(static_cast<std::int64_t>(pair.host) * pair.memory);
        to_issue_ -= offer.size();
        multiply_due_ = t + multiply_cycles_;
    }
    if (e.handoff) {
        products_.swap(multiplying_);
        index_ = 0;
        add_due_ = t + add_cycles_;
    }
    if (e.retire) {
        sum_ = checked_sum(sum_, products_[index_++]);
        if (index_ == products_.size()) products_.clear();
        if (!to_add_) throw std::logic_error("Excess retirement");
        --to_add_;
        valid_ = e.last;
        add_due_ = t + add_cycles_;
    }
    const auto buffered = products_.empty() ? 0 : products_.size() - index_;
    if (to_add_ != to_issue_ + multiplying_.size() + buffered)
        throw std::logic_error("Lost or duplicate product");
}

}
