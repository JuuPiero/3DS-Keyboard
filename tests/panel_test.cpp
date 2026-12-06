#include "inputdeck/panel.h"
#include "inputdeck/telex.h"
#include <array>
#include <cstdio>
#include <cstdlib>

using namespace inputdeck;

void check(bool ok, const char* description) {
    if (!ok) {
        std::fprintf(stderr, "failed: %s\n", description);
        std::exit(1);
    }
}

int main() {
    Panel panel;
    auto tap = [&](int x, int y, std::uint64_t t) {
        check(panel.update({x, y, t, true}).type == EventType::None, "tap waits for release");
        return panel.update({0, 0, t + 50, false});
    };
    panel.update({48, 90, 0, true});
    check(panel.held().type == EventType::Key && panel.held().character == 'q', "held key while touching");
    check(panel.update({0, 0, 20, false}).character == 'q' && panel.held().type == EventType::None, "release ends hold");
    check(tap(48, 90, 0).character == 'q', "keyboard q");
    tap(22, 157, 100);
    check(tap(48, 90, 200).character == 'Q', "shift");
    check(tap(48, 90, 300).character == 'q', "shift resets");
    tap(245, 195, 400);
    check(tap(48, 90, 500).character == '{', "symbols");
    panel.update({300, 60, 600, true});
    check(panel.update({300, 60, 1040, true}).key == Key::Backspace, "held backspace");
    check(panel.update({0, 0, 1060, false}).type == EventType::None, "no extra backspace on release");
    tap(260, 20, 1100);
    check(panel.mode() == Mode::Split, "split tab");
    check(tap(260, 100, 1200).type == EventType::Click, "split pad tap");
    check(tap(260, 211, 1300).type == EventType::RightClick, "right click");
    panel.update({260, 100, 1400, true});
    auto moved = panel.update({270, 103, 1420, true});
    check(moved.type == EventType::Move && moved.dx == 10 && moved.dy == 3, "relative movement");
    check(panel.update({0, 0, 1450, false}).type == EventType::None, "swipe does not click");
    panel.update({260, 100, 1500, true});
    check(panel.update({260, 100, 1810, true}).type == EventType::DragStart, "hold starts drag");
    check(panel.update({270, 110, 1820, true}).type == EventType::DragMove, "drag movement");
    check(panel.update({0, 0, 1870, false}).type == EventType::DragEnd, "release ends drag");
    panel.update({0, 0, 1900, false, true});
    check(panel.mode() == Mode::Touchpad, "temporary touchpad");
    panel.update({100, 100, 1950, true, true});
    panel.update({100, 100, 2200, true, false});
    check(panel.update({0, 0, 2220, false}).type == EventType::None, "mode change discards held tap");
    check(panel.mode() == Mode::Split, "temporary mode restores split");
    panel.update({20, 90, 2250, true});
    panel.cancel();
    check(panel.update({0, 0, 2300, false}).type == EventType::None, "cancel discards key");

    tap(30, 230, 2400);
    check(panel.vietnamese(), "switch to Vietnamese in split mode");
    tap(30, 230, 2500);
    check(!panel.vietnamese(), "switch back to English");
    tap(83, 230, 2600);
    check(tap(16, 60, 2700).key == Key::Escape, "PC escape");
    check(tap(209, 96, 2800).key == Key::F12, "PC F12");
    tap(16, 195, 2900);
    tap(82, 230, 3000);
    const auto combo = tap(38, 90, 3100);
    check(combo.type == EventType::Key && (combo.modifiers & Ctrl), "one shot Ctrl across layers");
    check(!(tap(38, 90, 3200).modifiers & Ctrl), "Ctrl released after command");
    tap(140, 230, 3300);
    check(tap(135, 93, 3400).key == Key::Keypad9, "numeric keypad");
    check(tap(260, 100, 3500).type == EventType::Click, "first tap");
    check(tap(260, 100, 3660).type == EventType::DoubleClick, "double tap");
    check(tap(290, 212, 3750).type == EventType::MiddleClick, "middle click");
    panel.update({305, 100, 3900, true});
    auto wheel = panel.update({305, 114, 3920, true});
    check(wheel.type == EventType::Scroll && wheel.dx == 0 && wheel.dy == 14, "vertical scroll");
    panel.update({0, 0, 3950, false});
    panel.update({250, 190, 4000, true});
    wheel = panel.update({260, 190, 4020, true});
    check(wheel.type == EventType::Scroll && wheel.dx == 10 && wheel.dy == 0, "horizontal scroll");
    panel.update({0, 0, 4050, false});
    const auto type = [](std::string_view keys) {
        std::string output;
        for (const char ch : keys) {
            std::size_t start;
            std::string replacement;
            if (telex(output, ch, start, replacement)) output.replace(start, output.size() - start, replacement);
            else output.push_back(ch);
        }
        return output;
    };
    check(type("tieengs Vieetj") == u8"ti\u1ebfng Vi\u1ec7t", "Telex circumflex and tones");
    check(type("dduowngf") == u8"\u0111\u01b0\u1eddng", "Telex d and double horn");
    check(type("quas") == u8"qu\u00e1", "qu tone placement");
    check(type("ngawxn") == u8"ng\u1eb5n", "breve and tilde");
    check(type("asj") == u8"\u1ea1" && type("ass") == "as", "change or undo a tone");
    check(utf8::count(u8"Vi\u1ec7t") == 4 && utf8::advance(u8"Vi\u1ec7t", 3) == 5, "UTF-8 caret columns");
    std::array<std::uint16_t, 20> pixels{};
    const std::uint8_t glyph[] = {0x80,0,0,0,0,0,0,0};
    Framebuffer565 canvas(pixels.data(), 4, 3, 5, glyph, 'a', 1);
    canvas.fill({-1, -1, 3, 2}, 0xff0000);
    check(pixels[2] == 0xf800 && pixels[7] == 0xf800 && pixels[12] == 0, "fill rotation and clip");
    canvas.text(3, 2, "a", 0xffffff);
    check(pixels[15] == 0xffff && pixels[16] == 0, "glyph rotation and pitch");
    panel.draw(canvas);
    drawPointer(canvas, 3, 2);
    check(!panel.needsDraw(), "drawing consumes repaint request");
    std::puts("InputDeck3DS tests passed");
}
