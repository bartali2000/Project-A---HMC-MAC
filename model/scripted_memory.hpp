#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace hmc_mac::model {

// A present request address or response pointer means valid. The response
// references the service's storage and is readable until commit().
struct ReadInputs {
    std::optional<std::size_t> address;
    bool response_ready;
};

struct ReadOutputs {
    bool request_ready;
    const std::vector<std::int32_t>* response;
};

class ScriptedMemory {
public:
    ScriptedMemory(std::vector<std::int32_t> image, std::vector<unsigned> delays,
                   std::size_t block_bytes);

    // Simulation setup check. Live handshakes use only the two channels.
    void validate_range(std::size_t first_byte, std::size_t blocks) const;
    ReadOutputs evaluate() const;
    void commit(const ReadInputs& inputs);

private:
    std::vector<std::int32_t> image_;
    std::vector<unsigned> delays_;
    std::size_t block_bytes_;
    std::size_t reads_issued_ = 0;
    std::optional<std::vector<std::int32_t>> pending_;
    unsigned wait_edges_ = 0;
};

}
