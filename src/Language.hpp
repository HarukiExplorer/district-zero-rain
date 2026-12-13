#pragma once

#include <string_view>

namespace neon {

enum class Language { Japanese, English };

struct Phrase {
    std::string_view ja{}, en{};
    constexpr std::string_view in(Language language) const {
        return language==Language::English ? en : ja;
    }
};

} // namespace neon
