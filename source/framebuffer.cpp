#include "inputdeck/panel.h"
#include <algorithm>

namespace inputdeck {
namespace {
std::uint16_t rgb565(Color c) {
    return static_cast<std::uint16_t>(((c >> 8) & 0xf800) | ((c >> 5) & 0x07e0) | ((c >> 3) & 31));
}
}
Framebuffer565::Framebuffer565(std::uint16_t* pixels, int width, int height, int pitch,
                               const std::uint8_t* glyphs, int first, int count)
    : pixels_(pixels), width_(width), height_(height), pitch_(pitch), glyphs_(glyphs), first_(first), count_(count) {}

void Framebuffer565::fill(Rect a, Color color) {
    const int left = std::max(a.x, 0), top = std::max(a.y, 0);
    const int right = std::min(a.x + a.width, width_), bottom = std::min(a.y + a.height, height_);
    if (!pixels_ || right <= left || bottom <= top) return;
    for (int x = left; x < right; ++x)
        std::fill_n(pixels_ + x * pitch_ + height_ - bottom, bottom - top, rgb565(color));
}

void Framebuffer565::text(int x, int y, std::string_view text, Color color) {
    if (!glyphs_ || !pixels_) return;
    const auto pixel = rgb565(color);
    for (const unsigned char ch : text) {
        const int index = ch - first_;
        if (index >= 0 && index < count_) {
            const auto* glyph = glyphs_ + index * 8;
            for (int row = 0; row < 8; ++row) {
                if (y + row < 0 || y + row >= height_) continue;
                for (int col = 0; col < 8; ++col) {
                    if (x + col >= 0 && x + col < width_ && (glyph[row] & (0x80 >> col)))
                        pixels_[(x + col) * pitch_ + height_ - 1 - (y + row)] = pixel;
                }
            }
        }
        x += 8;
    }
}
}
