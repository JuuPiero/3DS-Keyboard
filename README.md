# InputDeck3DS

Reusable QWERTY keyboard and relative touchpad for the Nintendo 3DS bottom screen. The 320x240 panel offers a full keyboard, a full touchpad and a split layout. The keyboard uses staggered PC-style QWERTY rows, with an extra PC page for function, navigation and system keys and a NUM page for the numeric keypad. Ctrl, Alt, Shift and GUI are latched until the next key. Caps Lock remains enabled until toggled. The touchpad supports relative movement, single and double taps, right and middle clicks, edge scrolling and hold-to-drag.

## Integrate

Build `source/panel.cpp`, `source/framebuffer.cpp` and `source/telex.cpp` as C++17 and add `include` to the include path. CMake also exposes an `inputdeck` static library. Neither the library nor its desktop tests require libctru or CodeDeck3DS.

1. Keep an `inputdeck::Panel` in your application. Poll touch and call `update({x, y, timeMs, touching, temporaryTouchpad})` once per frame, including when the contact is released. Pass a monotonic timestamp in milliseconds.
2. Handle the returned events. Keyboard events carry a printable character or a command such as Tab or Backspace. Pointer events carry relative movement. Scroll carries pixel deltas from swiping the right edge (vertical) or the bottom edge (horizontal). A double click follows the first Click when a second tap lands nearby within 330 ms. The host owns the cursor, button actions, text selection and clipboard. Set `temporaryTouchpad` from a physical button if desired.
3. Implement `Canvas::fill` and `Canvas::text` for your renderer and call `draw()` when you repaint the panel. For libctru's RGB565 console framebuffer, use the included `Framebuffer565` adapter. Pass the rotated framebuffer pitch and the console's optional glyph table. The host presents the frame.
4. Call `cancel()` when switching views and clearing any drag state in the host. A pending touch is ignored until release.

Games that read keys as held (WASD movement) can ask `held()` each frame: it returns the key under the finger while it rests on a key (key events themselves fire on release). `modifiers()` returns the latched modifiers, Shift included.

`drawPointer()` is an optional arrow renderer for the host's cursor layer. CodeDeck3DS uses it on the top screen.

## Vietnamese input

The EN / VI button switches input mode. Use Panel::vietnamese() to decide whether to pass a character to inputdeck::telex() with the UTF-8 text before the caret. On success, replace the returned byte range with the returned UTF-8 string. The host is responsible for drawing Vietnamese glyphs and moving its cursor by code point. Telex output uses precomposed characters.

## Desktop tests

Build with CMake and run CTest. The test feeds touch samples through the panel and checks key events, layout switches, gesture transitions, cancellation and rotated framebuffer drawing.

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```
