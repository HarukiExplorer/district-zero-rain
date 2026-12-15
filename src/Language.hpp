#pragma once

#include <string_view>

namespace neon {

enum class Language { Japanese, English };

// Dialogue files and font runs are UTF-8. Keep every cursor on a code point.
inline constexpr std::string_view firstGlyph(std::string_view text) {
    if(text.empty()) return {};
    std::size_t end=1;
    while(end<text.size() && (static_cast<unsigned char>(text[end])&0xc0)==0x80) ++end;
    return text.substr(0,end);
}

struct Phrase {
    std::string_view ja{}, en{};
    constexpr std::string_view in(Language language) const {
        return language==Language::English ? en : ja;
    }
};

} // namespace neon
