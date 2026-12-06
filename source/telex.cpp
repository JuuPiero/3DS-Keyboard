#include "inputdeck/telex.h"
#include <algorithm>

namespace inputdeck {
namespace utf8 {
char32_t read(std::string_view text, std::size_t& offset) {
    if (offset >= text.size()) return 0;
    const unsigned first = static_cast<unsigned char>(text[offset++]);
    if (first < 0x80) return first;
    int n = first >= 0xf0 && first <= 0xf4 ? 3 : first >= 0xe0 && first <= 0xef ? 2 :
            first >= 0xc2 && first <= 0xdf ? 1 : 0;
    if (!n || offset + n > text.size()) return U'\ufffd';
    char32_t value = first & (0x7f >> (n + 1));
    for (int i = 0; i < n; ++i) {
        const unsigned byte = static_cast<unsigned char>(text[offset + i]);
        if ((byte & 0xc0) != 0x80) return U'\ufffd';
        value = (value << 6) | (byte & 63);
    }
    if ((n == 2 && value < 0x800) || (n == 3 && value < 0x10000) ||
        (value >= 0xd800 && value <= 0xdfff) || value > 0x10ffff) return U'\ufffd';
    offset += n;
    return value;
}
std::size_t count(std::string_view text) {
    std::size_t offset = 0, size = 0;
    while (offset < text.size()) { read(text, offset); ++size; }
    return size;
}
std::size_t advance(std::string_view text, std::size_t columns) {
    std::size_t offset = 0;
    while (columns && offset < text.size()) { read(text, offset); --columns; }
    return offset;
}
}

namespace {
constexpr char32_t vowels[][7] = {
    U"\u0061\u00e1\u00e0\u1ea3\u00e3\u1ea1",
    U"\u0103\u1eaf\u1eb1\u1eb3\u1eb5\u1eb7",
    U"\u00e2\u1ea5\u1ea7\u1ea9\u1eab\u1ead",
    U"\u0065\u00e9\u00e8\u1ebb\u1ebd\u1eb9",
    U"\u00ea\u1ebf\u1ec1\u1ec3\u1ec5\u1ec7",
    U"\u0069\u00ed\u00ec\u1ec9\u0129\u1ecb",
    U"\u006f\u00f3\u00f2\u1ecf\u00f5\u1ecd",
    U"\u00f4\u1ed1\u1ed3\u1ed5\u1ed7\u1ed9",
    U"\u01a1\u1edb\u1edd\u1edf\u1ee1\u1ee3",
    U"\u0075\u00fa\u00f9\u1ee7\u0169\u1ee5",
    U"\u01b0\u1ee9\u1eeb\u1eed\u1eef\u1ef1",
    U"\u0079\u00fd\u1ef3\u1ef7\u1ef9\u1ef5",
    U"\u0041\u00c1\u00c0\u1ea2\u00c3\u1ea0",
    U"\u0102\u1eae\u1eb0\u1eb2\u1eb4\u1eb6",
    U"\u00c2\u1ea4\u1ea6\u1ea8\u1eaa\u1eac",
    U"\u0045\u00c9\u00c8\u1eba\u1ebc\u1eb8",
    U"\u00ca\u1ebe\u1ec0\u1ec2\u1ec4\u1ec6",
    U"\u0049\u00cd\u00cc\u1ec8\u0128\u1eca",
    U"\u004f\u00d3\u00d2\u1ece\u00d5\u1ecc",
    U"\u00d4\u1ed0\u1ed2\u1ed4\u1ed6\u1ed8",
    U"\u01a0\u1eda\u1edc\u1ede\u1ee0\u1ee2",
    U"\u0055\u00da\u00d9\u1ee6\u0168\u1ee4",
    U"\u01af\u1ee8\u1eea\u1eec\u1eee\u1ef0",
    U"\u0059\u00dd\u1ef2\u1ef6\u1ef8\u1ef4",
};
char32_t lower(char32_t ch) { return ch >= U'A' && ch <= U'Z' ? ch + 32 : ch; }

struct Vowel { int row = -1, tone = 0; };
Vowel identify(char32_t ch) {
    for (int row = 0; row < 24; ++row)
        for (int tone = 0; tone < 6; ++tone)
            if (vowels[row][tone] == ch) return {row, tone};
    return {};
}
bool letter(char32_t ch) {
    return (lower(ch) >= U'a' && lower(ch) <= U'z') ||
           ch == U'\u0111' || ch == U'\u0110' || identify(ch).row >= 0;
}
void append(std::string& out, char32_t ch) {
    if (ch < 128) out.push_back(static_cast<char>(ch));
    else {
        if (ch >= 0x800) out.push_back(static_cast<char>(0xe0 | (ch >> 12)));
        out.push_back(static_cast<char>((ch < 0x800 ? 0xc0 : 0x80) | ((ch >> 6) & (ch < 0x800 ? 31 : 63))));
        out.push_back(static_cast<char>(0x80 | (ch & 63)));
    }
}
std::size_t tonePosition(const std::u32string& word) {
    std::size_t positions[3]{};
    std::size_t size = 0, shaped = word.npos;
    for (std::size_t i = 0; i < word.size(); ++i) {
        const auto v = identify(word[i]);
        if (v.row < 0) continue;
        if (i == 1 && i + 1 < word.size() && identify(word[i + 1]).row >= 0 &&
            ((lower(word[0]) == U'q' && lower(word[i]) == U'u') ||
             (lower(word[0]) == U'g' && lower(word[i]) == U'i'))) continue;
        const int row = v.row % 12;
        if (row == 4 || row == 8 || row == 7 || row == 2 || row == 1) shaped = i;
        if (size < 3) positions[size++] = i;
    }
    if (shaped != word.npos) return shaped;
    if (size == 0) return word.npos;
    if (size == 1) return positions[0];
    if (size == 3) return positions[1];
    return positions[1] + 1 < word.size() ? positions[1] : positions[0];
}
}

bool telex(std::string_view prefix, char key, std::size_t& start, std::string& replacement) {
    const auto typed = lower(static_cast<unsigned char>(key));
    if (typed < U'a' || typed > U'z' || prefix.empty()) return false;
    std::u32string word;
    start = prefix.size();
    while (start && word.size() < 48) {
        auto pos = start - 1;
        while (pos && (static_cast<unsigned char>(prefix[pos]) & 0xc0) == 0x80) --pos;
        auto next = pos;
        auto ch = utf8::read(prefix, next);
        if (next != start || !letter(ch)) break;
        word.push_back(ch);
        start = pos;
    }
    if (word.empty()) return false;
    std::reverse(word.begin(), word.end());

    if (typed == U'd' && lower(word.back()) == U'd') {
        word.back() = word.back() == U'D' ? U'\u0110' : U'\u0111';
    } else if (typed == U'd' && (word.back() == U'\u0110' || word.back() == U'\u0111')) {
        word.back() = word.back() == U'\u0110' ? U'D' : U'd';
        word.push_back(static_cast<unsigned char>(key));
    } else {
        const int last = identify(word.back()).row;
        int oldTone = 0;
        for (auto& ch : word) {
            auto v = identify(ch);
            if (v.tone) { oldTone = v.tone; ch = vowels[v.row][0]; }
        }
        constexpr std::u32string_view toneKeys = U" sfrxj";
        const auto command = toneKeys.find(typed);
        auto target = tonePosition(word);
        bool changed = false;
        int tone = oldTone;
        if (target != word.npos && command != toneKeys.npos) {
            tone = oldTone == static_cast<int>(command) ? 0 : static_cast<int>(command);
            if (!tone) word.push_back(static_cast<unsigned char>(key));
            changed = true;
        } else if (typed == U'z' && oldTone) {
            tone = 0;
            changed = true;
        } else if (last >= 0) {
            const int row = last % 12, caps = last - row;
            int shape = -1;
            if (typed == U'a' && (row == 0 || row == 2)) shape = row == 0 ? 2 : 0;
            if (typed == U'e' && (row == 3 || row == 4)) shape = row == 3 ? 4 : 3;
            if (typed == U'o' && (row == 6 || row == 7)) shape = row == 6 ? 7 : 6;
            if (typed == U'w' && (row == 0 || row == 1)) shape = row == 0 ? 1 : 0;
            if (typed == U'w' && (row == 6 || row == 8)) shape = row == 6 ? 8 : 6;
            if (typed == U'w' && (row == 9 || row == 10)) shape = row == 9 ? 10 : 9;
            if (shape >= 0) {
                word.back() = vowels[caps + shape][0];
                if (shape < row) word.push_back(static_cast<unsigned char>(key));
                if (shape == 8 && word.size() > 1) {
                    const auto u = identify(word[word.size() - 2]).row;
                    if (u >= 0 && u % 12 == 9) word[word.size() - 2] = vowels[u + 1][0];
                }
                changed = true;
            }
        }
        if (!changed) {
            if (!oldTone) return false;
            word.push_back(static_cast<unsigned char>(key));
        }
        target = tonePosition(word);
        if (tone && target != word.npos) word[target] = vowels[identify(word[target]).row][tone];
    }
    replacement.clear();
    for (const auto ch : word) append(replacement, ch);
    return true;
}
}
