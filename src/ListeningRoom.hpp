#pragma once

#include <algorithm>
#include <bit>
#include <cstdint>
#include <cstddef>

namespace neon::music {

enum Track : std::size_t {
    CelticDanmaku,
    OldQuarter, Viaduct, RelayDistrict, Tideworks, Cathedral, Observatory,
    BossOldQuarter, BossViaduct, BossRelay, BossTideworks, BossCathedral, BossObservatory,
    RollCallMusic, VoicesMusic, KnocksMusic, FirstTrainMusic, TrackCount
};

// Track indices double as save bits. Append new tracks, never reorder these.
struct Collection {
    static constexpr std::uint32_t All=(1u<<TrackCount)-1u;
    std::uint32_t mask{1u};
    bool sequence{};
    bool operator==(const Collection&) const = default;
    bool owns(Track track) const { return track<TrackCount && (mask & (1u<<track)); }
    int count() const { return std::popcount(mask); }
    void add(Track track) {
        if(track<TrackCount) mask|=1u<<track;
    }
    Track following(Track track,int direction=1) const {
        if(!direction || track>=TrackCount) return track;
        for(std::size_t i=1;i<TrackCount;++i) {
            const auto next=Track((track+(direction<0?TrackCount-i:i))%TrackCount);
            if(owns(next)) return next;
        }
        return track;
    }
};

// A reading follows the actual mixer voice, including time spent on the
// title before entering the room. Empty while the chosen take is loading.
struct Readout {
    Track track{TrackCount};
    double seconds{}, end{};
};

struct ListeningRoom {
    Collection records{};
    Track playing{CelticDanmaku}, cursor{CelticDanmaku};
    Readout head{};
    bool cover{};

    static constexpr int tabs=3;
    static constexpr int group(Track track) {
        return track<BossOldQuarter ? 0 : track<RollCallMusic ? 1 : 2;
    }
    static constexpr Track first(int group) {
        return group==0 ? CelticDanmaku : group==1 ? BossOldQuarter : group==2 ? RollCallMusic : TrackCount;
    }
    static constexpr int rows(int group) { return int(first(group+1)-first(group)); }
    int tab() const { return group(cursor); }
    bool browse(int page,int row) {
        if(page<0 || page>=tabs || row<0 || row>=rows(page)) return false;
        const auto before=cursor;
        cursor=Track(first(page)+row);
        return before!=cursor;
    }
    bool step(int horizontal,int vertical) {
        if(horizontal) {
            const int page=(tab()+(horizontal>0?1:-1)+tabs)%tabs;
            return browse(page,group(playing)==page ? int(playing-first(page)) : 0);
        }
        const auto row=int(cursor-first(tab()));
        return browse(tab(),(row+std::clamp(vertical,-1,1)+rows(tab()))%rows(tab()));
    }
    bool choose() {
        if(!records.owns(cursor)) return false;
        if(cursor!=playing) head={};
        playing=cursor;
        return true;
    }
    // A manual skip starts from the audible track, even while the
    // pointer is browsing a different side or the sleeve is open.
    bool skip(int direction) {
        const auto next=records.following(playing,direction);
        if(next==playing) return false;
        cursor=next;
        return choose();
    }
    void turnOver() {
        if(!records.sequence || head.track!=playing || head.end<2.0 || head.seconds<head.end-1.7) return;
        const auto next=records.following(playing);
        if(playing==next) return;
        if(cursor==playing) cursor=next;
        playing=next;
        head={};
    }
};

} // namespace neon::music
