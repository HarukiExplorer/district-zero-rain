#pragma once

#include "Language.hpp"

#include <cmath>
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
    // Keep a trailing quotation or answer together when it fits on the
    // last row. Only consider breaks already legal for this language.
    std::size_t clause=0;
    float bestCost=2.f;
    const auto prefer=[&](std::size_t end,bool punctuation) {
        if(used<width*(punctuation?.32f:.48f) || used>width*(punctuation?.83f:.77f)) return;
        // Keep a pair of words together instead of stranding a short last
        // word. A sentence boundary takes priority over perfect balance.
        const float cost=std::abs(used-width*.55f)+(punctuation?0.f:width);
        if(clause<=start || cost<bestCost) {
            clause=end;
            bestCost=cost;
        }
    };
    const auto finish=[&](std::size_t end) {
        if(clause<=start || clause>=end) return end;
        float remaining=0;
        for(auto tail=value.substr(clause+(words?1:0));!tail.empty();) {
            const auto c=firstGlyph(tail);
            if(c=="\n") break;
            remaining+=advance(c);
            if(remaining>width) return end;
            tail.remove_prefix(c.size());
        }
        return clause;
    };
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
                if(word!=at) {
                    space=at;
                    prefer(at,!previous.empty() && std::string_view(".?!,…”").find(previous)!=std::string_view::npos);
                }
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
            if(!open && !tail && !(glyph=="…" && previous=="…")) {
                legal=at;
                if((!previous.empty() && std::string_view("。？！、」』").find(previous)!=std::string_view::npos)
                   || glyph=="「" || glyph=="『") prefer(at,true);
                else if(!previous.empty() && std::string_view("はをがも").find(previous)!=std::string_view::npos)
                    prefer(at,false);
            }
            hang=close(glyph) && !close(firstGlyph(value.substr(next))) && used<=width;
        }
        if(at>start && used+dx>width && !hang) {
            if(words && word>start) {
                const auto end=finish(space);
                emit(start,end);
                start=at=word=end==space?word:end+1;
                previous={};
            } else {
                const auto end=!words && legal>start ? finish(legal) : at;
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
