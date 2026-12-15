#pragma once

#include "FlightRecord.hpp"
#include "Menu.hpp"

#include <sstream>
#include <stdexcept>

namespace neon::tape_tests {

inline void check() {
    using namespace music;
    const auto expect=[](bool ok,const char* message){ if(!ok) throw std::runtime_error(message); };
    constexpr float tick=1.f/60.f;
    constexpr Input open{.menu={.openMusic=true}},back{.menu={.back=true}},yes{.start=true};
    for(const int width:{540,900,1280,1680}) {
        const auto view=practiceViewport(width,720);
        const TapeLayout layout{view.compact};
        const auto hit=[&](Screen screen,MenuButton b,int rows=7,bool cover=false,bool several=true) {
            const auto canvas=screen==Screen::Title?titleViewport(width,720):view;
            const int x=int(canvas.x+canvas.scale*(b.x+b.width*.5f));
            const int y=int(canvas.y+canvas.scale*(b.y+b.height*.5f));
            return menuAt(screen,x,y,width,720,false,false,0,false,false,false,false,false,false,false,
                          {.tapeRows=rows,.cover=cover,.moreTapes=several});
        };
        expect(hit(Screen::Title,MusicButton)==MenuCommand::OpenMusic,"Music room button not reachable");
        expect(hit(Screen::Title,LanguageButton)==MenuCommand::ChangeLanguage,"Music room stole language button");
        for(int tab=0;tab<3;++tab) {
            expect(hit(Screen::ListeningRoom,layout.tab(tab))==musicTab(tab),"Music page out of sync");
            for(int row=0;row<7;++row) {
                const int rows=ListeningRoom::rows(tab);
                expect(hit(Screen::ListeningRoom,layout.row(row),rows)==(row<rows ? musicRow(row) : MenuCommand::None),
                       "Invisible music row can be clicked");
            }
        }
        for(bool next:{false,true}) {
            const auto b=layout.wind(next);
            expect(hit(Screen::ListeningRoom,b)==(next?MenuCommand::NextTape:MenuCommand::PreviousTape),
                   "Tape transport did not line up with the key");
            expect(hit(Screen::ListeningRoom,b,7,true)==MenuCommand::CoverArt,"Sleeve leaked the deck controls");
            expect(hit(Screen::ListeningRoom,b,7,false,false)==MenuCommand::None,"Transport was active on the only tape");
        }
        for(int i=0;i<3;++i) {
            const auto action=i==0?MenuCommand::RepeatMode:i==1?MenuCommand::CoverArt:MenuCommand::ReturnToTitle;
            expect(hit(Screen::ListeningRoom,layout.footer(i))==action,"Music footer missed its target");
            expect(hit(Screen::ListeningRoom,layout.footer(i),7,true)==MenuCommand::CoverArt,"Art exposed a hidden button");
        }
    }

    Game g;
    g.update(tick,open);
    expect(g.screen==Screen::ListeningRoom && g.listening.records.count()==1 &&
           selectedTrack(g)==CelticDanmaku,"Fresh collection should contain the title");
    g.update(tick,{.menu={.tapeStep=-1}});
    expect(g.events.empty() && g.listening.playing==CelticDanmaku,"A one-track library played a phantom skip");
    for(int tab=0;tab<3;++tab) {
        g.update(tick,{.menu={.musicTab=tab}});
        for(int row=0;row<ListeningRoom::rows(tab);++row) {
            g.update(tick,{.menu={.musicRow=row}});
            expect(selectedTrack(g)==CelticDanmaku && g.listening.records.count()==1,
                   "A locked tape changed the mix or unlocked itself");
        }
    }
    g.update(tick,{.menu={.showCover=true}});
    g.update(tick,back);
    expect(g.screen==Screen::ListeningRoom && !g.listening.cover,"Cannot return from album art");
    g.update(tick,back);
    expect(g.screen==Screen::Title,"Back launched the game");
    for(int i=1;i<=ExtraSector;++i) {
        g.startPractice(i);
        g.update(tick,{});
        expect(g.listening.records.owns(StageTracks[i-1]),"A route lost its music");
        g.bossPhase=1;
        collect(g);
        expect(g.listening.records.owns(BossTracks[i-1]),"Guardian song missing");
    }
    expect(g.listening.records.count()==13,"A run reset did not retain encountered tracks");
    g.screen=Screen::GameOver;
    collect(g);
    g.screen=Screen::Victory;
    collect(g);
    expect(g.listening.records.count()==13,"A reprise spoiled an ending");
    for(int final=0;final<4;++final) {
        Game won;
        won.sector=FinalSector;
        won.screen=Screen::Victory;
        won.story={bool(final&1),bool(final&2)};
        won.update(tick,{});
        expect(won.listening.records.owns(Track(RollCallMusic+final)) && won.listening.records.count()==2,
               "Wrong ending added to the library");
    }

    Game room;
    auto& deck=room.listening;
    deck.records.add(OldQuarter);
    deck.records.add(BossCathedral);
    room.update(tick,{.menu={.direction=-1}});
    room.update(tick,{.menu={.direction=-1}});
    room.update(tick,yes);
    expect(room.screen==Screen::ListeningRoom,"Cannot reach music from the title cursor");
    room.update(tick,{.menu={.direction=1}});
    room.update(tick,yes);
    expect(selectedTrack(room)==OldQuarter,"Keyboard selection did not start the chosen tape");
    deck.head={OldQuarter,96.6,98.};
    room.update(tick,{.menu={.changeRepeat=true}});
    room.update(tick,{});
    expect(deck.playing==BossCathedral && deck.cursor==deck.playing,"Sequence didn't skip locked tracks");
    room.update(tick,{.menu={.musicTab=0}});
    room.update(tick,{.menu={.direction=1}});
    deck.head={BossCathedral,65.,66.};
    room.update(tick,{});
    expect(deck.playing==CelticDanmaku && deck.cursor==OldQuarter,"Sequence stole the browsing cursor");
    deck.head={OldQuarter,97.,98.};
    room.update(tick,{});
    expect(deck.playing==CelticDanmaku,"Stale mixer readout advanced a different track");

    deck.head={CelticDanmaku,97.,98.};
    room.update(tick,{.menu={.tapeStep=-1}});
    expect(deck.playing==BossCathedral && deck.cursor==BossCathedral && deck.head.track==TrackCount &&
           room.events.size()==1 && room.events[0].kind==EventKind::MenuConfirm,
           "Manual rewind raced auto-advance or skipped from the browsing cursor");
    room.update(tick,{.menu={.showCover=true}});
    room.update(tick,{.menu={.tapeStep=1}});
    expect(deck.playing==CelticDanmaku && deck.cover && deck.records.sequence,"Transport opened the cover or lost repeat mode");
    room.update(tick,back);
    deck.head={CelticDanmaku,97.,98.};
    room.update(tick,{.menu={.changeRepeat=true}});
    expect(deck.playing==CelticDanmaku && !deck.records.sequence,"Switching to one-song repeat skipped the ending");
    for(int i=0;i<int(TrackCount);++i) {
        Collection one;
        one.mask=0;
        one.add(Track(i));
        expect(one.following(Track(i),-1)==Track(i) && one.following(Track(i))==Track(i),"Singleton transport drift");
        for(int j=i+1;j<int(TrackCount);++j) {
            auto pair=one;
            pair.add(Track(j));
            expect(pair.following(Track(i),-1)==Track(j) && pair.following(Track(j))==Track(i) &&
                   pair.following(Track(i))==Track(j) && pair.following(Track(j),-1)==Track(i),
                   "Tape transport stopped inside a run of locked tracks");
        }
    }

    FlightRecord record;
    record.capture(room,false,10,10);
    std::stringstream data;
    record.write(data);
    data<<"listening-v1 -1 1\nlistening-v1 4 1\nlistening-v1 131071 1 junk\n";
    const auto loaded=FlightRecord::read(data);
    expect(loaded==record,"Saved collection did not round-trip or accepted malformed records");
    FlightRecord legacy;
    legacy.district(Difficulty::Easy,1)=1230;
    legacy.encounters.mark(4,Difficulty::Hard,false,2,false,true);
    legacy.encounters.mark(ExtraSector,Difficulty::Ultimate,true,1,false,true);
    legacy.restoreSelections(room);
    expect(deck.records.count()==5 && deck.records.owns(OldQuarter) && deck.records.owns(BossOldQuarter) &&
           deck.records.owns(BossTideworks) && deck.records.owns(BossRelay),
           "Legacy unlocks must follow real encounters and omit unproven endings");
}
} // namespace neon::tape_tests
