#include "crc16.hpp"

namespace cdh {

std::uint16_t crc16_ccitt_false(std::span<const std::uint8_t> data) noexcept {
    (void)data;  // placeholder: silences the unused-parameter warning (-Werror would fail the build)
    return 0;
}

}  // namespace cdh