#pragma once
#include <cstdint>
#include <string_view>

namespace inputdeck {
struct Rect { int x, y, width, height; };
using Color = std::uint32_t; // 0xRRGGBB
class Canvas {
public:
    virtual ~Canvas() = default;
    virtual void fill(Rect area, Color color) = 0;
    virtual void text(int x, int y, std::string_view text, Color color) = 0; // 8 px advance
};
enum class Mode { Keyboard, Touchpad, Split };
enum class Key {
    None, Character, Tab, Backspace, Enter, Space, Escape, Delete, Insert,
    Home, End, PageUp, PageDown, Left, Right, Up, Down,
    F1, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12,
    PrintScreen, ScrollLock, Pause, Menu, NumLock,
    Keypad0, Keypad1, Keypad2, Keypad3, Keypad4, Keypad5, Keypad6, Keypad7, Keypad8, Keypad9,
    KeypadDecimal, KeypadDivide, KeypadMultiply, KeypadSubtract, KeypadAdd, KeypadEnter
};
enum Modifier : unsigned { Shift = 1, Ctrl = 2, Alt = 4, Super = 8, CapsLock = 16 };
enum class EventType { None, Key, Move, Click, DoubleClick, RightClick, MiddleClick, Scroll, DragStart, DragMove, DragEnd };
struct Sample {
    int x, y;
    std::uint64_t timeMs;
    bool touching;
    bool temporaryTouchpad = false;
};
struct Event {
    EventType type = EventType::None;
    Key key = Key::None;
    char character = 0;
    int dx = 0, dy = 0;
    unsigned modifiers = 0;
};
class Panel {
public:
    bool vietnamese() const { return vietnamese_; }
    Mode mode() const { return effective_; }
    // Feed all samples, including release. One semantic event at most per sample.
    Event update(Sample sample);
    void cancel();
    // The key button under the finger right now (type Key while a key is held, None otherwise).
    // Key events fire on release; games that need "held" state (WASD) read this every frame.
    Event held() const;
    // Latched modifiers (Shift, Ctrl, Alt, Super) and Caps Lock as they apply to the next key.
    unsigned modifiers() const { return modifiers_ | (shift_ ? unsigned(Shift) : 0u); }
    bool needsDraw() const { return dirty_; }
    void draw(Canvas& canvas);
private:
    struct Button { Rect area{}; char label[12]{}; Key key = Key::None; char ch = 0; int action = 0; };
    struct Layout { Button buttons[80]{}; unsigned count = 0; Rect pad{}; };
    Layout layout() const;
    Event activate(const Button& button);
    Mode mode_ = Mode::Keyboard, effective_ = Mode::Keyboard;
    int pressed_ = -1, x_ = 0, y_ = 0, startX_ = 0, startY_ = 0;
    std::uint64_t since_ = 0, repeatAt_ = 0;
    bool vietnamese_ = false;
    int page_ = 0, wheelAxis_ = 0, clickX_ = 0, clickY_ = 0;
    unsigned modifiers_ = 0;
    std::uint64_t lastClick_ = 0;
    bool pendingClick_ = false;
    bool dirty_ = true, shift_ = false, symbols_ = false, touching_ = false;
    bool blocked_ = false, pad_ = false, moved_ = false, drag_ = false, repeated_ = false;
};
void drawPointer(Canvas& canvas, int x, int y);

// Optional adapter for a rotated RGB565 LCD buffer. Pitch is measured in pixels.
class Framebuffer565 final : public Canvas {
public:
    Framebuffer565(std::uint16_t* pixels, int width, int height, int pitch,
                   const std::uint8_t* glyphs = nullptr, int first = 0, int count = 0);
    void fill(Rect area, Color color) override;
    void text(int x, int y, std::string_view text, Color color) override;
private:
    std::uint16_t* pixels_;
    int width_, height_, pitch_;
    const std::uint8_t* glyphs_;
    int first_, count_;
};
}
