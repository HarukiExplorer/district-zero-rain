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
    std::size_t legal=0;
    std::string_view previous;
    const auto close=[](std::string_view c) {
        return !c.empty() && std::string_view("。、？！：；」』】）〉》”’").find(c)!=std::string_view::npos;
    };
    while(at<value.size()) {
        const auto glyph=firstGlyph(value.substr(at));
        const auto next=at+glyph.size();
        if(glyph=="\n") {
            emit(start,at);
            start=at=word=space=legal=next;
            previous={};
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
        if(!words && at==start && glyph=="　") {
            start=at=next;
            continue;
        }
        const float dx=advance(glyph);
        // Keep an opening quote with its word, paired ellipses together and
        // small kana off the left margin. Hang at most one closing mark.
        bool hang=false;
        if(!words) {
            const bool open=!previous.empty() && std::string_view("「『【（〈《“‘").find(previous)!=std::string_view::npos;
            const bool tail=close(glyph) || std::string_view("ぁぃぅぇぉっゃゅょァィゥェォッャュョー々").find(glyph)!=std::string_view::npos;
            if(!open && !tail && !(glyph=="…" && previous=="…")) legal=at;
            hang=close(glyph) && !close(firstGlyph(value.substr(next))) && used<=width;
        }
        if(at>start && used+dx>width && !hang) {
            if(words && word>start) {
                emit(start,space);
                start=at=word;
            } else {
                const auto end=!words && legal>start ? legal : at;
                emit(start,end);
                start=at=end;
                legal=end;
                previous={};
            }
            used=0;
            continue;
        }
        previous=glyph;
        used+=dx;
        at=next;
    }
    emit(start,value.size());
}

} // namespace neon
