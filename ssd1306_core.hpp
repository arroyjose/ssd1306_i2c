#pragma once

#include <cstddef>
#include <cstdint>

namespace ssd1306 {

inline constexpr uint8_t height = 32;
inline constexpr uint8_t width = 128;
inline constexpr uint8_t i2c_address = 0x3c;
inline constexpr uint32_t i2c_clock_khz = 400;

inline constexpr uint8_t page_height = 8;
inline constexpr uint8_t num_pages = height / page_height;
inline constexpr std::size_t buffer_len = num_pages * width;

enum class Command : uint8_t {
    set_mem_mode = 0x20,
    set_col_addr = 0x21,
    set_page_addr = 0x22,
    set_horiz_scroll = 0x26,
    set_scroll = 0x2e,
    set_disp_start_line = 0x40,
    set_contrast = 0x81,
    set_charge_pump = 0x8d,
    set_seg_remap = 0xa0,
    set_entire_on = 0xa4,
    set_all_on = 0xa5,
    set_norm_disp = 0xa6,
    set_inv_disp = 0xa7,
    set_mux_ratio = 0xa8,
    set_disp = 0xae,
    set_com_out_dir = 0xc0,
    set_disp_offset = 0xd3,
    set_disp_clk_div = 0xd5,
    set_precharge = 0xd9,
    set_com_pin_cfg = 0xda,
    set_vcom_desel = 0xdb,
};

[[nodiscard]] constexpr uint8_t value(Command command) noexcept {
    return static_cast<uint8_t>(command);
}

[[nodiscard]] constexpr uint8_t value(Command command, uint8_t flags) noexcept {
    return static_cast<uint8_t>(value(command) | flags);
}

struct RenderArea {
    uint8_t start_col{};
    uint8_t end_col{};
    uint8_t start_page{};
    uint8_t end_page{};

    [[nodiscard]] constexpr std::size_t buffer_length() const noexcept {
        return (end_col - start_col + 1) * (end_page - start_page + 1);
    }
};

[[nodiscard]] constexpr RenderArea full_area() noexcept {
    return RenderArea{
        .start_col = 0,
        .end_col = width - 1,
        .start_page = 0,
        .end_page = num_pages - 1,
    };
}

[[nodiscard]] constexpr uint8_t com_pin_config() noexcept {
    if constexpr (width == 128 && height == 32) {
        return 0x02;
    } else if constexpr (width == 128 && height == 64) {
        return 0x12;
    } else {
        return 0x02;
    }
}

[[nodiscard]] constexpr int font_index(uint8_t ch) noexcept {
    if (ch >= 'A' && ch <= 'Z') {
        return ch - 'A' + 1;
    }
    if (ch >= '0' && ch <= '9') {
        return ch - '0' + 27;
    }
    return 0;
}

} // namespace ssd1306
