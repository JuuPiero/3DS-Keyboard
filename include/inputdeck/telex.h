#pragma once
#include <cstddef>
#include <string>
#include <string_view>

namespace inputdeck {
namespace utf8 {
char32_t read(std::string_view text, std::size_t& offset);
std::size_t count(std::string_view text);
std::size_t advance(std::string_view text, std::size_t columns);
}
// Rewrites only the word immediately before the caret. Returns true when a
// replacement is available, including the newly typed key if it remains literal.
bool telex(std::string_view prefix, char key, std::size_t& start, std::string& replacement);
}
