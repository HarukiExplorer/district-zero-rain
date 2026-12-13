#pragma once

#include "Language.hpp"

#include <cstddef>
#include <string_view>

namespace neon {

// Lay out the whole message first. The typewriter can now reveal a prefix
// within each fixed row without moving an unfinished word to the next row.
template<class Width,class Row>
void messageRows(std::string_view value, Language language, float width, Width advance, Row emit) {
    const bool words=language==Language::English;
    std::size_t start=0,at=0,word=0,space=0;
    float used=0;
    while(at<value.size()) {
        auto next=at+1;
        while(next<value.size() && (static_cast<unsigned char>(value[next])&0xc0)==0x80)++next;
        const auto glyph=value.substr(at,next-at);
        if(glyph=="\n") {
            emit(start,at);
            start=at=word=space=next;
            used=0;
            continue;
        }
        if(words && glyph==" ") {
            if(at==start) start=next;
            else {
                if(word!=at) space=at;
                word=next;
                used+=advance(glyph);
            }
            at=next;
            continue;
        }
        const bool hang=!words && (glyph=="。" || glyph=="、" || glyph=="？" ||
                                   glyph=="！" || glyph=="」" || glyph=="』");
        const float dx=advance(glyph);
        if(at>start && used+dx>width && !hang) {
            if(words && word>start) {
                emit(start,space);
                start=at=word;
            } else {
                emit(start,at);
                start=at;
            }
            used=0;
            continue;
        }
        used+=dx;
        at=next;
    }
    emit(start,value.size());
}

} // namespace neon
