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
    check(last.finished && last.response && last.response->valid_words == 1, "single word");
}

void full_request() {
    SingleVault vault(std::vector<std::int32_t>(128), std::vector<unsigned>(32, 1), 16);
    vault.start(0, 128);
    for (unsigned i = 0; i < 32; ++i) {
        check(vault.step(true).read_address == i * 16, "configured stride");
        const auto e = vault.step(true);
        check(e.accepted && e.response && e.response->valid_words == 4 && e.finished == (i == 31),
              "128-pair request");
    }
}

void request_boundaries() {
    SingleVault vault(std::vector<std::int32_t>(17), {5, 1});
    check(!vault.step(true).response, "idle before start");
    for (auto count : {0, 129}) {
        try { vault.start(0, count); }
        catch (const std::invalid_argument&) { continue; }
        throw std::runtime_error("invalid length accepted");
    }
    try { vault.start(4, 1); throw std::runtime_error("unaligned start accepted"); }
    catch (const std::invalid_argument&) {}
    try { vault.start(64, 1); throw std::runtime_error("incomplete block accepted"); }
    catch (const std::out_of_range&) {}
    vault.start(32, 1);
    check(vault.step(true).read_address == 32, "last full block");
    try { vault.start(0, 1); throw std::runtime_error("second request accepted"); }
    catch (const std::logic_error&) {}
    for (int t = 2; t < 6; ++t) check(!vault.step(true).response, "early response");
    auto e = vault.step(true);
    check(e.cycle == 6 && e.finished && e.response && e.response->valid_words == 1,
          "delay five at nonzero issue cycle");
    try { vault.start(0, 9); throw std::runtime_error("missing delay accepted"); }
    catch (const std::out_of_range&) {}
    vault.start(0, 8);
    check(vault.step(true).read_address == 0 && vault.step(true).finished, "reuse last delay");
    for (auto bytes : {0, 3}) {
        try { SingleVault invalid({}, {}, bytes); }
        catch (const std::invalid_argument&) { continue; }
        throw std::runtime_error("invalid block size accepted");
    }
    try { SingleVault invalid({}, {0}); throw std::runtime_error("zero delay accepted"); }
    catch (const std::invalid_argument&) {}
}

// Exercise the service without a controller. Hold the second request until ready.
void scripted_channels() {
    ScriptedMemory memory({-1, 2, 3, 4}, {2, 1}, 8);
    check(memory.evaluate().request_ready, "idle memory");
    memory.commit({0, true});
    check(!memory.evaluate().response, "delay two");
    memory.commit({8, false});
    for (int edge = 2; edge <= 5; ++edge) {
        const auto outputs = memory.evaluate();
        check(!outputs.request_ready && outputs.response, "one outstanding block");
        check(*outputs.response == std::vector<std::int32_t>({-1, 2}), "held response");
        memory.commit({8, edge == 5});
    }
    check(memory.evaluate().request_ready && !memory.evaluate().response, "release");
    memory.commit({8, true});
    const auto next = memory.evaluate();
    check(next.response && *next.response == std::vector<std::int32_t>({3, 4}),
          "only accepted reads advance the delay script");
    memory.commit({{}, true});
    check(!memory.evaluate().response, "response consumed once");
}

int main() {
    scripted_channels();
    request_boundaries();
    two_block_trace();
    full_request();
}
