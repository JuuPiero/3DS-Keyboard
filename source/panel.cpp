#include "inputdeck/panel.h"
#include <algorithm>
#include <cstdlib>
#include <initializer_list>

namespace inputdeck {
namespace {
constexpr int shiftAction = 1, symbolAction = 2, modeAction = 3, rightAction = 6, languageAction = 7;
constexpr int pcAction = 8, numpadAction = 9, middleAction = 10, modifierAction = 16;
constexpr Color background = 0x101924, surface = 0x1b2a3c, rim = 0x2b4055;
constexpr Color light = 0xe8f2fa, muted = 0xa3b7ca, selected = 0x146d82, active = 0x178f96;
constexpr int holdMs = 300, slop = 4;
bool inside(Rect a, int x, int y) {
    return x >= a.x && x < a.x + a.width && y >= a.y && y < a.y + a.height;
}
void centered(Canvas& canvas, Rect a, std::string_view label, Color color) {
    canvas.text(a.x + (a.width - int(label.size()) * 8) / 2, a.y + (a.height - 8) / 2, label, color);
}
void tile(Canvas& c, Rect a, Color fill, Color border) {
    c.fill({a.x + 1, a.y, a.width - 2, a.height}, border);
    c.fill({a.x, a.y + 1, a.width, a.height - 2}, border);
    c.fill({a.x + 1, a.y + 1, a.width - 2, a.height - 2}, fill);
}
}

Panel::Layout Panel::layout() const {
    Layout result;
    const auto add = [&](Rect area, std::string_view label, Key key = Key::None, char ch = 0, int action = 0) {
        if (result.count >= sizeof(result.buttons) / sizeof(result.buttons[0])) return;
        auto& b = result.buttons[result.count++];
        b.area = area;
        label.copy(b.label, sizeof(b.label) - 1);
        b.key = key;
        b.ch = ch;
        b.action = action;
    };
    add({8, 8, 96, 27}, "KEYBOARD", Key::None, 0, modeAction);
    add({111, 8, 98, 27}, "TOUCHPAD", Key::None, 0, modeAction + 1);
    add({216, 8, 96, 27}, "SPLIT", Key::None, 0, modeAction + 2);
    const bool split = effective_ == Mode::Split;
    if (effective_ != Mode::Keyboard) {
        const int x = split ? 230 : 8;
        result.pad = {x, 49, 312 - x, 148};
        const int half = (312 - x) / 2;
        add({x, 202, half - 2, 28}, "R", Key::None, 0, rightAction);
        add({x + half, 202, half, 28}, "M", Key::None, 0, middleAction);
    }
    if (effective_ == Mode::Touchpad) return result;

    add({8, 223, 54, 15}, vietnamese_ ? "VI" : "EN", Key::None, 0, languageAction);
    const int width = split ? 215 : 304;
    add({66, 223, 46, 15}, "PC", Key::None, 0, pcAction);
    add({116, 223, 46, 15}, "NUM", Key::None, 0, numpadAction);
    if (page_) {
        struct Keycap { const char* label; Key key; unsigned modifier = 0; };
        const auto caps = [&](int y, std::initializer_list<Keycap> row) {
            int x = 8, index = 0;
            for (const auto& key : row) {
                const int next = 8 + ++index * width / int(row.size());
                add({x, y, next - x - 2, 29}, key.label, key.key, 0,
                    key.modifier ? modifierAction + int(key.modifier) : 0);
                x = next;
            }
        };
        if (page_ == 1) {
            caps(49, {{"ESC",Key::Escape},{"F1",Key::F1},{"F2",Key::F2},{"F3",Key::F3},{"F4",Key::F4},{"F5",Key::F5},{"F6",Key::F6}});
            caps(82, {{"F7",Key::F7},{"F8",Key::F8},{"F9",Key::F9},{"F10",Key::F10},{"F11",Key::F11},{"F12",Key::F12}});
            caps(115, {{"INS",Key::Insert},{"DEL",Key::Delete},{"HOME",Key::Home},{"END",Key::End},{"PGUP",Key::PageUp},{"PGDN",Key::PageDown}});
            caps(148, {{"<",Key::Left},{"^",Key::Up},{"v",Key::Down},{">",Key::Right},{"PRT",Key::PrintScreen},{"SCR",Key::ScrollLock},{"BRK",Key::Pause}});
            caps(181, {{"CTRL",Key::None,Ctrl},{"ALT",Key::None,Alt},{split ? "SHF" : "SHIFT",Key::None,Shift},{"CAPS",Key::None,CapsLock},{"GUI",Key::None,Super},{"MENU",Key::Menu}});
        } else {
            caps(49, {{"NUM",Key::NumLock},{"/",Key::KeypadDivide},{"*",Key::KeypadMultiply},{"-",Key::KeypadSubtract}});
            caps(82, {{"7",Key::Keypad7},{"8",Key::Keypad8},{"9",Key::Keypad9},{"+",Key::KeypadAdd}});
            caps(115, {{"4",Key::Keypad4},{"5",Key::Keypad5},{"6",Key::Keypad6},{"ENTER",Key::KeypadEnter}});
            caps(148, {{"1",Key::Keypad1},{"2",Key::Keypad2},{"3",Key::Keypad3},{".",Key::KeypadDecimal}});
            caps(181, {{"0",Key::Keypad0}});
        }
        return result;
    }
    const bool capital = shift_ != ((modifiers_ & CapsLock) != 0);
    struct Row {
        int y;
        int units;
        int used = 0;
    };
    const auto key = [&](Row& row, int units, std::string_view title, Key type, char ch = 0, int action = 0) {
        const int x = 8 + width * row.used / row.units;
        row.used += units;
        const int next = 8 + width * row.used / row.units;
        const auto area = Rect{x, row.y, next - x - 2, 29};
        add(area, title.substr(0, std::max(1, (area.width - 2) / 8)), type, ch, action);
    };
    const auto characters = [&](Row& row, std::string_view letters) {
        for (const char ch : letters) key(row, 2, std::string_view(&ch, 1), Key::Character, ch);
    };
    Row numbers{49, 29};
    characters(numbers, symbols_ || shift_ ? "~!@#$%^&*()_+" : "\x60" "1234567890-=");
    key(numbers, 3, split ? "<" : "BS", Key::Backspace);
    Row qwerty{82, 29};
    key(qwerty, 3, split ? "T" : "TAB", Key::Tab);
    characters(qwerty, symbols_ ? "{}[]()<>+-_/" : capital ?
        (shift_ ? "QWERTYUIOP{}|" : "QWERTYUIOP[]\\") : (shift_ ? "qwertyuiop{}|" : "qwertyuiop[]\\"));
    Row home{115, 29};
    key(home, 4, split ? "CAP" : "CAPS", Key::None, 0, modifierAction + CapsLock);
    if (symbols_) characters(home, "=!?|&^%~_;:");
    else if (capital) characters(home, shift_ ? "ASDFGHJKL:\"" : "ASDFGHJKL;'");
    else characters(home, shift_ ? "asdfghjkl:\"" : "asdfghjkl;'");
    key(home, 3, split ? "RET" : "ENT", Key::Enter);
    Row bottom{148, 29};
    key(bottom, 5, split ? "SHF" : "SHIFT", Key::None, 0, shiftAction);
    if (symbols_) characters(bottom, "\"'\\/:;,.@#");
    else if (capital) characters(bottom, shift_ ? "ZXCVBNM<>?" : "ZXCVBNM,./");
    else characters(bottom, shift_ ? "zxcvbnm<>?" : "zxcvbnm,./");
    key(bottom, 4, "SHF", Key::None, 0, shiftAction);
    Row space{181, 29};
    key(space, 5, "CTRL", Key::None, 0, modifierAction + Ctrl);
    key(space, 4, "ALT", Key::None, 0, modifierAction + Alt);
    key(space, 12, "SPACE", Key::Space);
    key(space, 4, "#+=", Key::None, 0, symbolAction);
    key(space, 4, "GUI", Key::None, 0, modifierAction + Super);
    return result;
}

void Panel::cancel() {
    blocked_ = touching_;
    pressed_ = -1;
    pad_ = drag_ = pendingClick_ = false;
    dirty_ = true;
}

Event Panel::held() const {
    if (!touching_ || blocked_ || pad_ || pressed_ < 0) return {};
    const auto keys = layout();
    if (unsigned(pressed_) >= keys.count) return {};
    const auto& b = keys.buttons[pressed_];
    if (b.action != 0 || b.key == Key::None) return {};
    return {EventType::Key, b.key, b.ch, 0, 0, modifiers()};
}

Event Panel::activate(const Button& b) {
    if (b.action == rightAction || b.action == middleAction) {
        pendingClick_ = false;
        return {b.action == rightAction ? EventType::RightClick : EventType::MiddleClick};
    }
    if (b.action == pcAction || b.action == numpadAction) {
        const int page = b.action == pcAction ? 1 : 2;
        page_ = page == page_ ? 0 : page;
    } else if (b.action >= modifierAction) {
        const auto modifier = unsigned(b.action - modifierAction);
        if (modifier == Shift) shift_ = !shift_;
        else modifiers_ ^= modifier;
    } else if (b.action == languageAction) vietnamese_ = !vietnamese_;
    else if (b.action >= modeAction) mode_ = static_cast<Mode>(b.action - modeAction);
    else if (b.action == shiftAction) { shift_ = !shift_; symbols_ = false; }
    else if (b.action == symbolAction) { symbols_ = !symbols_; shift_ = false; }
    else if (b.key != Key::None) {
        const unsigned flags = modifiers_ | (shift_ ? unsigned(Shift) : 0);
        shift_ = false;
        modifiers_ &= CapsLock;
        return {EventType::Key, b.key, b.ch, 0, 0, flags};
    }
    return {};
}

Event Panel::update(Sample s) {
    const auto next = s.temporaryTouchpad ? Mode::Touchpad : mode_;
    if (next != effective_) {
        const bool wasDragging = drag_;
        cancel();
        effective_ = next;
        if (wasDragging) return {EventType::DragEnd};
    }
    if (blocked_) {
        touching_ = s.touching;
        if (!s.touching) blocked_ = false;
        return {};
    }
    if (!touching_ && !s.touching) return {};
    const auto keys = layout();
    if (!touching_) {
        touching_ = dirty_ = true;
        startX_ = x_ = s.x;
        startY_ = y_ = s.y;
        since_ = s.timeMs;
        repeatAt_ = s.timeMs + 430;
        repeated_ = moved_ = drag_ = false;
        pressed_ = -1;
        pad_ = inside(keys.pad, s.x, s.y);
        wheelAxis_ = !pad_ ? 0 : s.x >= keys.pad.x + keys.pad.width - 13 ? 1 :
            s.y >= keys.pad.y + keys.pad.height - 13 ? 2 : 0;
        if (!pad_) {
            for (unsigned i = 0; i < keys.count; ++i)
                if (inside(keys.buttons[i].area, s.x, s.y)) { pressed_ = int(i); break; }
        }
        return {};
    }
    if (!s.touching) {
        touching_ = false;
        dirty_ = true;
        const int released = pressed_;
        pressed_ = -1;
        if (pad_) {
            pad_ = false;
            if (drag_) { drag_ = false; return {EventType::DragEnd}; }
            if (!wheelAxis_ && !moved_ && s.timeMs - since_ < holdMs) {
                const bool twice = pendingClick_ && s.timeMs - lastClick_ <= 330 &&
                    std::abs(x_ - clickX_) + std::abs(y_ - clickY_) <= 14;
                pendingClick_ = !twice;
                lastClick_ = s.timeMs;
                clickX_ = x_;
                clickY_ = y_;
                return {twice ? EventType::DoubleClick : EventType::Click};
            }
            pendingClick_ = false;
        } else if (released >= 0 && !repeated_ && inside(keys.buttons[released].area, x_, y_)) {
            const auto event = activate(keys.buttons[released]);
            effective_ = s.temporaryTouchpad ? Mode::Touchpad : mode_;
            return event;
        }
        return {};
    }
    const int dx = s.x - x_, dy = s.y - y_;
    x_ = s.x;
    y_ = s.y;
    if (pad_) {
        if (wheelAxis_) {
            pendingClick_ = false;
            if ((wheelAxis_ == 1 && dy) || (wheelAxis_ == 2 && dx))
                return {EventType::Scroll, Key::None, 0, wheelAxis_ == 2 ? dx : 0, wheelAxis_ == 1 ? dy : 0};
            return {};
        }
        if (!moved_ && std::abs(s.x - startX_) + std::abs(s.y - startY_) >= slop) moved_ = true;
        if (!drag_ && !moved_ && s.timeMs - since_ >= holdMs) {
            pendingClick_ = false;
            drag_ = dirty_ = true;
            return {EventType::DragStart};
        }
        if ((drag_ || moved_) && (dx || dy)) {
            pendingClick_ = false;
            return {drag_ ? EventType::DragMove : EventType::Move, Key::None, 0, dx, dy};
        }
    } else if (pressed_ >= 0) {
        const auto& b = keys.buttons[pressed_];
        if (!inside(b.area, s.x, s.y)) { pressed_ = -1; dirty_ = true; }
        else if (b.key == Key::Backspace && s.timeMs >= repeatAt_) {
            repeated_ = true;
            repeatAt_ = s.timeMs + 65;
            return {EventType::Key, Key::Backspace, 0, 0, 0, modifiers_ | (shift_ ? unsigned(Shift) : 0)};
        }
    }
    return {};
}

void Panel::draw(Canvas& c) {
    dirty_ = false;
    const auto keys = layout();
    c.fill({0, 0, 320, 240}, background);
    c.fill({8, 40, 304, 1}, rim);
    for (unsigned i = 0; i < keys.count; ++i) {
        const auto& b = keys.buttons[i];
        const bool on = b.action == modeAction + static_cast<int>(effective_) ||
                        (b.action == pcAction && page_ == 1) || (b.action == numpadAction && page_ == 2) ||
                        (b.action >= modifierAction && ((modifiers_ & unsigned(b.action - modifierAction)) ||
                            (b.action == modifierAction + Shift && shift_))) ||
                        (b.action == languageAction && vietnamese_) || (b.action == shiftAction && shift_) || (b.action == symbolAction && symbols_);
        tile(c, b.area, int(i) == pressed_ ? active : on ? selected : surface, rim);
        centered(c, b.area, b.label, light);
    }
    const auto p = keys.pad;
    if (p.width > 0) {
        tile(c, p, surface, drag_ ? active : rim);
        for (int y = p.y + 9; y < p.y + p.height - 5; y += 12)
            for (int x = p.x + 9; x < p.x + p.width - 5; x += 12) c.fill({x, y, 1, 1}, rim);
        c.fill({p.x + p.width - 13, p.y + 2, 1, p.height - 15}, rim);
        c.fill({p.x + 2, p.y + p.height - 13, p.width - 4, 1}, rim);
        // Keep labels clear of both scroll strips, including in the narrow split layout.
        const Rect content{p.x + 5, p.y + 5, p.width - 22, p.height - 22};
        const int center = content.y + content.height / 2;
        const bool narrow = content.width < 120;
        centered(c, {content.x, center - 14, content.width, 12},
                 drag_ ? "DRAG" : narrow ? "PAD" : "TRACKPAD", light);
        if (narrow) {
            centered(c, {content.x, center, content.width, 12}, "Tap", muted);
            centered(c, {content.x, center + 12, content.width, 12}, "Hold", muted);
        } else {
            centered(c, {content.x, center, content.width, 12}, "Tap to click   Hold to drag", muted);
        }
    } else c.text(172, 226, "L: TRACKPAD", muted);
}

void drawPointer(Canvas& c, int x, int y) {
    // classic arrow, hotspot at the tip (x, y): 'o' = outline, '#' = fill; the tail leans down-right
    static const char* const shape[] = {
        "o",
        "oo",
        "o#o",
        "o##o",
        "o###o",
        "o####o",
        "o#####o",
        "o######o",
        "o#######o",
        "o########o",
        "o#####oooo",
        "o##o##o",
        "o#o o##o",
        "oo  o##o",
        "     o##o",
        "     o##o",
        "      oo",
    };
    for (int row = 0; row < static_cast<int>(sizeof shape / sizeof shape[0]); ++row) {
        const char* line = shape[row];
        for (int col = 0; line[col];) {  // one fill per run of the same pixel kind
            const char kind = line[col];
            int end = col;
            while (line[end] == kind) ++end;
            if (kind != ' ') c.fill({x + col, y + row, end - col, 1}, kind == 'o' ? background : 0x85f8fa);
            col = end;
        }
    }
}
}
