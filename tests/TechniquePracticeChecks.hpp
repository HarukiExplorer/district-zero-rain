#pragma once

#include "FlightRecord.hpp"
#include "FlightLayout.hpp"
#include "GuardianScore.hpp"
#include "Menu.hpp"
#include "TechniquePreview.hpp"
#include <sstream>
#include <stdexcept>

namespace neon::technique_practice_tests {

inline void checkPersonalBest(const TechniqueTake& sample) {
    const auto require=[](bool ok,const char* why){ if(!ok) throw std::runtime_error(why); };
    constexpr float dt=TechniquePreview::Tick;
    Input start,again,pause,back,bomb;
    start.start=true; again.menu.techniques=true; pause.pause=true; back.menu.back=true; bomb.bomb=true;
    Game g(77);
    g.practice=true;
    g.screen=Screen::TechniqueSelect;
    g.journal={sample};
    g.update(dt,start);
    // Test the final contact window without depending on the route draw.
    auto last=[&](bool contact=false) {
        g.elapsed=4.f;
        g.bossDischarge.firedAt=2.f;
        ++g.enemies.front().volley;
        if(contact) {
            auto& b=g.bullets.emplace_back();
            b.pos=g.player.pos;
            b.radius=3.f;
        }
        g.update(dt,{});
    };
    auto nextLoop=[&] {
        for(int i=0;i<65 && g.drillResetIn>0;++i) g.update(dt,{});
        require(g.drillResetIn==0 && g.player.lives==3 && g.elapsed==0 && !g.drillRecord,"Practice did not advance");
    };
    auto awarded=[&] { return std::count_if(g.events.begin(),g.events.end(),[](const auto& e){return e.kind==EventKind::CleanDrill;}); };
    last();
    require(awarded()==1 && g.drillRecord && g.drillStreak==1 && g.journal.front().perfectRun==1,
            "An unassisted drill did not earn its first mark");
    const float hold=g.drillResetIn;
    g.update(dt,pause); g.update(dt,{});
    require(g.drillResetIn==hold && !awarded(),"A paused result repeated or consumed its award");
    g.update(dt,again);
    require(g.drillStreak==1 && !g.drillRecord,"Skipping a completed result broke its streak");
    g.update(dt,again);
    require(g.drillStreak==0 && g.journal.front().perfectRun==1,"Discarding a live attempt kept its streak");
    last(); require(!g.drillRecord,"Equal streak was treated as a new record"); nextLoop();
    last(true);
    require(g.player.deathbombTime>0 && !g.drillResetIn && !awarded(),"Pending final collision awarded a clean dodge");
    g.bullets.clear();
    g.update(dt,{});
    require(g.drillResetIn<=0 && g.player.deathbombTime>0,"Last round left the screen before the collision verdict");
    g.update(dt,bomb);
    require(g.drillResetIn>0 && !g.drillStreak && !awarded(),"Rescue bomb earned a clean mark");
    nextLoop();
    last(); nextLoop();
    g.update(dt,bomb); g.player.bombs=StartingBombs; g.player.invulnerable=0;
    last();
    require(g.drillResetIn>0 && !g.drillStreak && !awarded(),"Refilling a bomb hid its use");
    nextLoop();
    last(); nextLoop();
    last(true); g.bullets.clear();
    for(int i=0;i<60 && !g.drillResetIn;++i) g.update(dt,{});
    require(g.player.lives==2 && !g.drillStreak && !awarded(),"A real loss preserved the run");
    nextLoop();
    for(int n=1;n<=4;++n) {
        last();
        require(g.drillStreak==std::min(n,3) && g.journal.front().perfectRun==g.drillStreak &&
                g.drillRecord==(n==2 || n==3) && awarded()==1 && g.recordScore()==0,
                "A capped streak duplicated its prize or affected scoring");
        nextLoop();
    }
    g.update(dt,pause); g.update(dt,back);
    require(g.screen==Screen::TechniqueSelect && g.drillStreak==0,"Journal kept an active streak");
    auto lock=sample;
    lock.playerX=.29f;
    recordTechnique(g.journal,lock);
    require(g.journal.size()==1 && g.journal.front().perfectRun==3 && g.journal.front().playerX==.29f,
            "Learning a new lock lost the best run");
    lock.pilot=sample.pilot==Pilot::Nagi?Pilot::Shion:Pilot::Nagi;
    recordTechnique(g.journal,lock);
    require(g.journal.size()==2 && !g.journal.back().perfectRun,"Marks jumped between pilots");
    FlightRecord fresh;
    fresh.capture(g,false,8,7);
    std::stringstream file;
    fresh.write(file);
    const auto saved=FlightRecord::read(file);
    require(saved==fresh,"Drill marks did not survive reload");
    const auto line=file.str();
    const auto marker=line.find(" clean 3");
    require(marker!=std::string::npos,"Missing clean mark field");
    for(const std::string& value:{std::string{},std::string{" clean -2"},std::string{" clean 100000000000000"}}) {
        auto legacy=line;
        legacy.replace(marker,8,value);
        std::istringstream old(legacy);
        const auto read=FlightRecord::read(old);
        require(read.journal.size()==2 && read.journal[0].perfectRun==0 && read.journal[1]==lock && read.settings==fresh.settings,
                "Optional record damage affected another field");
    }
}

inline void checkStudyReel(const TechniqueTake& take) {
    const auto require=[](bool ok,const char* why){ if(!ok) throw std::runtime_error(why); };
    constexpr float dt=TechniquePreview::Tick;
    struct Mark { int frame; EventKind kind; int beat; };
    std::vector<Mark> marks;
    TechniquePreview actual;
    const int cues=take.cueCount(),total=cues+take.beats;
    for(int n=1;n<=900 && int(marks.size())<total;++n) {
        const auto& g=actual.update(take,dt,false);
        for(const auto& e:g.events) {
            if(e.kind==EventKind::SignatureWarning || e.kind==EventKind::SignaturePreview ||
               (e.kind==EventKind::EnemyShot && e.enemyAttack==EnemyAttack::Signature))
                marks.push_back({n,e.kind,e.beat});
        }
    }
    require(int(marks.size())==total && marks.front().kind==EventKind::SignatureWarning &&
            marks[cues].kind==EventKind::EnemyShot,"Wrong number or order of cue and volley detents");
    TechniquePreview preview;
    StudySeek seek{};
    auto jump=[&](int index,int direction,int wanted) {
        seek={seek.serial+1,index,direction};
        int budget=80;
        do {
            preview.update(take,dt,true,true,0,seek);
        } while(preview.pendingMark()>=0 && --budget);
        const auto& target=marks[wanted];
        require(budget>0 && preview.lastMark()==wanted && preview.frame()==target.frame &&
                preview.frameOf(wanted)==target.frame,"Study seek stopped before or after the event");
        const auto& events=preview.flight()->events;
        require(std::any_of(events.begin(),events.end(),[&](const Event& e){
            return e.kind==target.kind && e.beat==target.beat;
        }),"A mark landed on a neighbouring cue or a stray bullet");
        preview.update(take,.1f,true,true,0,seek);
        require(preview.frame()==target.frame,"A held switch kept winding the paused study");
    };
    seek={1,total-1,0};
    preview.update(take,dt,true,true,0,seek);
    require(preview.pendingMark()==total-1 && preview.frame()<=12,
            "A cold jump tried to render the whole exercise at once");
    jump(0,0,0);
    jump(total-1,0,total-1);
    jump(-1,1,0);
    jump(-1,-1,total-1);
    for(int i=0;i<total;++i) jump(i,0,i);
    const int end=preview.frame();
    preview.update(take,dt,true,true,-1,seek);
    require(preview.frame()==end-1 && preview.lastMark()==total-2,"Single step lost after a jump");
    jump(-1,1,total-1);
    preview.update(take,dt,true,false);
    preview.update(take,dt,true,false);
    require(preview.frame()==end+1 && preview.pendingMark()<0,"Play failed to resume at the selected mark");
    preview.clear();
    require(preview.frameOf(0)<0 && preview.lastMark()<0 && !preview.atEnd(),"Stale study marks survived the menu");
}

inline void checkPreview(const TechniqueTake& saved) {
    const auto require=[](bool ok,const char* what){if(!ok) throw std::runtime_error(what);};
    constexpr float dt=TechniquePreview::Tick;
    auto alternate=saved;
    alternate.pilot=Pilot::Shion;
    alternate.playerX=.81f;
    Game menu(99);
    menu.screen=Screen::TechniqueSelect;
    menu.practice=true;
    menu.journal={saved,alternate};
    menu.player.score=15100;
    const auto log=menu.journal;
    const Input study{.menu={.studyTechnique=true}};
    menu.update(dt,Input{.menu={.studyTechnique=true,.techniqueRow=1}});
    require(menu.studyingTechnique && menu.techniqueCursor==1 && menu.screen==Screen::TechniqueSelect,
            "Hover study started a drill or opened the wrong row");
    TechniquePreview preview;
    const auto& take=menu.journal[menu.techniqueAt(menu.techniqueCursor)];
    const auto& g=preview.update(take,0.f,true);
    require(g.screen==Screen::Playing && g.player.power==take.power && g.pilot==take.pilot &&
            g.difficulty==take.difficulty && g.journal.size()==1 && g.practice && !g.recordScore(),
            "Study did not load the selected pilot and exercise in isolation");
    preview.update(take,dt,true);
    require(!g.elapsed,"Half speed skipped the first frame");
    preview.update(take,dt,true);
    require(g.elapsed==dt,"Half speed ran the wrong number of ticks");
    for(int frame=1;frame<125;++frame) preview.update(take,dt,false);
    const auto volley=preview.flight()->bullets;
    const int shots=int(volley.size());
    require(shots>0 && preview.frame()==125,"Missing live preview for stepping");
    const auto stopped=preview.flight()->elapsed;
    preview.update(take,.1f,true,true);
    require(preview.flight()->elapsed==stopped,"Paused sample kept moving");
    for(int i=1;i<=32;++i) preview.update(take,dt,true,true,-i);
    require(preview.frame()==93,"Step back skipped its checkpoint");
    for(int i=-31;i<=0;++i) preview.update(take,dt,true,true,i);
    require(preview.frame()==125 && preview.flight()->bullets.size()==volley.size(),
            "Frame stepping did not recover the same salvo");
    for(int i=0;i<shots;++i) {
        const auto& a=volley[i];
        const auto& b=preview.flight()->bullets[i];
        require(a.pos.x==b.pos.x && a.pos.y==b.pos.y && a.holdTime==b.holdTime &&
                a.velocity.x==b.velocity.x && a.velocity.y==b.velocity.y &&
                a.kind==b.kind && a.signature==b.signature,"Reverse stepping changed a projectile");
    }
    preview.clear();
    bool warned=false,live=false,finished=false;
    for(int i=0;i<900;++i) {
        const auto& frame=preview.update(take,dt,false);
        if(!frame.enemies.empty() && frame.enemies.front().tell.pattern==AttackPattern::Signature) warned=true;
        if(!frame.bullets.empty()) {
            require(warned,"Journal emitted a barrage before the warning");
            live=true;
        }
        if(frame.drillResetIn>0.f) {
            require(frame.bullets.empty() && frame.player.lives==3,
                    "A shot hitting the sample marker cut off the tail of the barrage");
            finished=true;
        }
        if(finished && frame.elapsed<.1f) break;
    }
    require(warned && live && finished && preview.flight()->elapsed<.1f && log==menu.journal &&
            menu.player.score==15100 && menu.screen==Screen::TechniqueSelect && menu.drillIndex<0,
            "A study changed the live pilot or did not loop the whole exercise");
    menu.update(dt,Input{.menu={.techniques=true}});
    require(menu.studyPaused,"The pause switch did not stop the study");
    menu.update(dt,Input{.menu={.techniques=true}});
    menu.update(dt,Input{.menu={.studyMark=take.cueCount()+take.beats}});
    require(!menu.studyPaused && !menu.studySeek.serial,"An absent mark paused the study");
    menu.update(dt,Input{.menu={.studyMark=0}});
    require(menu.studyPaused && menu.studySeek.mark==0 && menu.studySeek.serial==1,
            "Choosing a cue did not hold its frame");
    menu.update(dt,Input{.menu={.studyJump=1}});
    require(menu.studySeek.serial==2 && menu.studySeek.direction==1 &&
            menu.studySeek.mark<0 && log==menu.journal,"Cue jump modified the recorded exercise");
    menu.update(dt,Input{.menu={.horizontal=-1}});
    require(menu.studyingTechnique && menu.studyPaused && menu.techniqueCursor==1 && menu.studyStep==-1,
            "Frame controls launched a drill or selected another row");
    menu.update(dt,Input{.menu={.direction=-1}});
    require(!menu.studyPaused && !menu.studyStep && !menu.studySeek.serial,"Changed rows without resuming playback");
    const auto& other=preview.update(menu.journal[menu.techniqueAt(menu.techniqueCursor)],dt,true);
    require(other.pilot==alternate.pilot && other.bullets.empty() && !other.elapsed,
            "A new row kept the previous sample");
    menu.update(dt,Input{.menu={.back=true}});
    require(!menu.studyingTechnique && menu.screen==Screen::TechniqueSelect && !menu.techniqueCursor,
            "Closing study did not return to the selected row");
    preview.clear();
    require(!preview.flight(),"Closing the menu retained its sample");
    menu.update(dt,study);
    menu.update(dt,Input{.start=true});
    require(!menu.studyingTechnique && menu.screen==Screen::Playing && menu.drillIndex==1 &&
            !menu.player.invulnerable && !menu.elapsed && menu.pilot==alternate.pilot,
            "Launching from study inherited its shield or clock");

    for(float gx:{11.f,51.f,240.f,430.f,469.f}) for(float gy:{14.f,29.f,310.f,625.f})
        for(float dx:{-36.f,-11.f,0.f,21.f,37.f}) for(float dy:{-28.f,0.f,13.f,41.f}) {
            const Vec2 gap{gx,gy}, pilot{std::clamp(gx+dx,11.f,469.f),std::clamp(gy+dy,14.f,625.f)};
            const auto tag=orderTagAnchor(gap,pilot,FieldWidth);
            require(tag.x>=15 && tag.x<=FieldWidth-15 && tag.y>=7 && tag.y<=FieldHeight-7 &&
                    (std::abs(tag.x-pilot.x)>=42 || std::abs(tag.y-pilot.y)>=36),
                    "Ordered preview tally overlaps a captured pilot or the cabinet");
        }
    for(int width : {432,540,640,750,816,899,900,960,1143,1144,1152,1280,2048}) {
        const auto journal=journalLayout(width,720);
        const auto list=journal.view;
        require(list.scale==std::min(width/540.f,1.f) && list.x+59.f*list.scale>0 &&
                list.x+544.f*list.scale<width,"Journal clipped controls or shrank the rack");
        if(!list.compact) {
            const auto b=journal.preview;
            require(b.x-17.f>=544.f+31.f && list.x+(b.x+b.width+17.f)*list.scale<=width-23.f &&
                    b.y>=59.f && b.y+b.height+75.f<=720.f && std::abs(b.width*4.f-b.height*3.f)<.01f,
                    "The inline viewer clipped the cabinet or changed the gameplay aspect");
        }
        const auto view=studyViewport(width,720);
        const auto layout=patternStudyLayout(view.compact,width/view.scale);
        require(view.scale==std::min(width/640.f,1.f) &&
                std::abs(view.x+(layout.field.x+216.f)*view.scale-width*.5f)<.01f,
                "Reading a pattern resized the field while opening a side cabinet");
        const auto at=[&](MenuButton b,bool watching) {
            const auto& panel=watching?view:list;
            const int x=int(panel.x+panel.scale*(b.x+b.width*.5f));
            const int y=int(panel.y+panel.scale*(b.y+b.height*.5f));
            return menuAt(Screen::TechniqueSelect,x,y,width,720,true,true,5,true,true,false,false,false,false,watching);
        };
        using enum MenuCommand;
        require(at(StudyButton,false)==StudyTechnique && at(layout.start,true)==Launch && at(layout.play,true)==StudyPlay &&
                at(layout.back,true)==StudyTechnique && at(layout.previous,true)==StudyPrevious &&
                at(layout.next,true)==StudyNext && at(layout.field,true)==None &&
                (list.compact || at(journal.preview,false)==StudyTechnique),
                "Study controls overlapped hidden journal rows");
        const auto consoleAt=[&](MenuButton b,int cues,int shots,bool paused=false) {
            const int x=int(view.x+view.scale*(b.x+b.width*.5f));
            const int y=int(view.y+view.scale*(b.y+b.height*.5f));
            return menuAt(Screen::TechniqueSelect,x,y,width,720,true,true,1,false,false,false,false,false,false,true,
                          {.studyCues=cues,.studySalvos=shots,.studyPaused=paused});
        };
        require(consoleAt(layout.previous,1,1)==None && consoleAt(layout.next,1,1)==None &&
                consoleAt(layout.previous,1,1,true)==StudyPrevious && consoleAt(layout.next,1,1,true)==StudyNext,
                "A lone running reel had invisible step switches or lost its paused controls");
        for(int cues:{1,3}) for(int shots=1;shots<=5;++shots) {
            for(int mark=0;mark<cues+shots;++mark) {
                const bool fired=mark>=cues;
                const auto key=layout.key(fired,fired?mark-cues:mark,fired?shots:cues);
                require(studyMarkFor(consoleAt(key,cues,shots))==mark &&
                        (key.x+key.width<=layout.field.x || key.x>=layout.field.x+layout.field.width),
                        "Cue, frame step and launch controls share pixels");
            }
        }
        require(at(layout.jump(false),true)==StudyEarlier && at(layout.jump(true),true)==StudyLater &&
                studyMarkFor(StudyEarlier)<0 && studyMarkFor(Launch)<0,
                "Study jump switch stole another command");
    }
}

inline void checkDirectory() {
    const auto require=[](bool ok,const char* why){ if(!ok) throw std::runtime_error(why); };
    const auto sample=[&](int sector,int bar,bool mid=false) {
        TechniqueTake t{encounterTechnique(sector,bar,0,mid),Difficulty::Ultimate,Pilot::Shion,
                        sector,bar,1,1,0,4,.48f,506.f,.42f,497.f,92.f,1.44f,1.92f};
        t.beats=t.score().authoredBeats();
        require(t.valid(),"Invalid index sample");
        return t;
    };
    constexpr float dt=TechniquePreview::Tick;
    Game g;
    const auto first=sample(1,1,true);
    g.journal={first};
    require(!g.canTurnOpponent(),"Offered an index for one encounter");
    for(int bar=1;bar<=7;++bar) g.journal.push_back(sample(5,bar));
    g.journal.push_back(sample(1,1));
    g.journal.push_back(sample(3,1));
    g.journal.push_back(sample(5,8));
    g.observatoryJournal={sample(ExtraSector,1,true),sample(ExtraSector,10)};
    const auto book=g.journal;
    const auto extra=g.observatoryJournal;
    Input open,volume,next,prev,point,page,viewer,start,pause,back;
    open.menu.openPractice=true;
    volume.menu.techniques=true;
    next.menu.techniqueTurn=1; prev.menu.techniqueTurn=-1;
    point.menu.techniqueHover=2; page.menu.techniquePage=1;
    viewer.menu.studyTechnique=true;
    start.start=true; pause.pause=true; back.menu.back=true;
    g.update(dt,open); g.update(dt,volume);
    require(g.canTurnOpponent() && g.techniqueCount()==11 && g.techniqueCursor==2,"Unexpected first sheet");
    g.update(dt,next);
    require(g.techniqueCount()==1 && g.techniqueAt(0)==0 && g.techniqueAt(1)<0,"Lost the interceptor sheet");
    g.update(dt,next);
    require(g.techniqueCount()==1 && g.techniqueAt(0)==8,"Guardian and interceptor share a tab");
    g.update(dt,next);
    require(g.techniqueAt(0)==9 && g.techniqueCount()==1,"Offered an unseen opponent");
    g.update(dt,next);
    require(g.techniqueCount()==8 && g.techniqueAt(0)==10 && g.techniqueAt(1)==7,"Filtered order is wrong");
    for(int i=0;i<8;++i)
        require(g.directory.row(g.journal,g.techniqueAt(i))==i,"Index does not round trip");
    g.update(dt,point); g.update(dt,{});
    require(g.techniqueCursor==2 && g.screen==Screen::TechniqueSelect && g.drillIndex<0,
            "Pointing either started a drill or lost the selection");
    g.update(dt,viewer);
    require(g.studyingTechnique && g.techniqueAt(g.techniqueCursor)==6,"Viewer reverted to another row");
    g.update(dt,next);
    require(g.techniqueCount()==8 && g.techniqueCursor==2,"Turning in the viewer changed the opponent");
    g.update(dt,back);
    g.update(dt,page);
    point.menu.techniqueHover=4;
    g.update(dt,point);
    require(g.techniqueCursor==7 && g.techniqueAt(7)==1,"Hover on an empty row moved the cursor");
    g.update(dt,next);
    require(!g.directory.opponent && g.techniqueCursor==9,"All records lost the inspected attack");
    g.update(dt,prev);
    require(g.techniqueCount()==8 && g.techniqueCursor==7,"Reverse wrap forgot the last card");
    g.update(dt,next); g.update(dt,prev); g.update(dt,prev);
    g.update(dt,start);
    require(g.drillIndex==9 && g.screen==Screen::Playing && g.sector==3,"Started a filtered ordinal as a physical slot");
    g.update(dt,volume);
    g.drillResetIn=dt*.5f;
    g.update(dt,{});
    require(g.drillIndex==9,"Filtered reset lost the drill");
    g.update(dt,pause); g.update(dt,back);
    require(g.screen==Screen::TechniqueSelect && !g.techniqueCursor && g.techniqueCount()==1 && g.techniqueAt(0)==9,
            "Retry exit forgot the opponent");
    g.update(dt,volume);
    require(g.observatoryPage && g.techniqueCount()==2 && !g.directory.opponent,"Story tab leaked into Extra");
    g.update(dt,next); g.update(dt,start);
    require(g.extra && g.midbossPhase==1 && g.drillIndex==0,"Selected the wrong Extra pilot");
    g.update(dt,pause); g.update(dt,back);
    require(g.observatoryPage && g.techniqueCount()==1 && g.techniqueAt(0)==0,"Extra lost its tab");
    g.update(dt,volume);
    require(!g.observatoryPage && g.techniqueCount()==11 && !g.directory.opponent,"Extra tab leaked into story");
    require(g.journal==book && g.observatoryJournal==extra,"Browsing changed the recordings");
    g.update(dt,back);
    g.practicePlan={PracticeStart::Midboss,2};
    require(g.journalStart().index==0 && g.journalCover()==&g.journal[0],
            "Missing bar should still prefer the selected opponent");
    g.practiceSector=5; g.practicePlan={PracticeStart::Guardian,3};
    const auto* cover=g.journalCover();
    g.update(dt,volume);
    require(cover==&g.practiceJournal()[g.techniqueAt(g.techniqueCursor)],
            "Turned to a different take than the district cover");
    require(g.techniqueAt(g.techniqueCursor)==3 && !g.directory.opponent && g.techniqueCount()==11,
            "District practice did not turn to the requested bar in the full index");
    g.update(dt,back);
    g.practiceSector=ExtraSector; g.practicePlan={PracticeStart::Midboss,1};
    const auto firstExtra=g.journalStart();
    require(firstExtra.observatory && firstExtra.index==0 && g.journalCover()==&g.observatoryJournal[0],
            "Extra opened at the wrong pilot");
    g.observatoryJournal.clear();
    require(!g.journalStart().observatory && g.journalStart().index==10 && g.journalCover()==&g.journal[10],
            "Empty volume did not fall back to story");
    g.journal.clear();
    require(g.journalStart().index==-1 && !g.journalCover(),"Empty index advertised a hidden take");
}

inline void check() {
    checkDirectory();
    const auto require=[](bool ok,const char* message){if(!ok) throw std::runtime_error(message);};
    constexpr float tick=1.f/60.f;
    Input techniques; techniques.menu.techniques=true;
    Input back; back.menu.back=true;
    Input pause; pause.pause=true;
    Input open; open.menu.openPractice=true;
    Input confirm; confirm.start=true;
    Game g;
    g.setFieldWidth(480.f);
    g.update(tick,open); g.update(tick,techniques);
    require(g.screen==Screen::PracticeSelect && g.journal.empty(),"Unseen techniques were offered");

    // Record a real third-bar attack at a non-centred position. Its first visible
    // shot unlocks precisely this phase, difficulty and pilot.
    g.startPractice(5);
    g.screen=Screen::Playing; g.bossPhase=3; g.difficulty=Difficulty::Hard; g.pilot=Pilot::Kohaku;
    g.player.pos={137,508}; g.player.power=3; g.player.invulnerable=50;
    auto& boss=g.enemies.emplace_back(); boss.kind=EnemyKind::Boss;
    boss.maxHp=200; boss.hp=100; boss.techniqueActive=true;
    boss.pos=boss.origin={240,98}; boss.radius=27;
    while(boss.volley<32 && guardianTechnique(5,3,boss.volley)!=BossSignature::Palimpsest) ++boss.volley;
    require(boss.volley<32,"Final printing attack missing from the live score");
    boss.shotTimer=2;
    float duration=0.f; SignaturePlan original{};
    for(int i=0;i<220 && g.journal.empty();++i) {
        g.update(tick,{});
        if(boss.tell.pattern==AttackPattern::Signature) { original=boss.tell.signature; duration=boss.tell.duration; }
    }
    require(g.journal.size()==1 && original.kind==BossSignature::Palimpsest,"Real discharge missing from journal");
    const auto saved=g.journal[0];
    checkPreview(saved);
    checkStudyReel(saved);
    const TechniqueTake relayStudy{BossSignature::RelayEcho,Difficulty::Ultimate,Pilot::Shion,3,1,3,1,0,
                                    4,.48f,506.f,.42f,497.f,92.f,1.44f,1.92f};
    require(relayStudy.valid() && relayStudy.cueCount()==3,"Lost the three distinct radio cues");
    checkStudyReel(relayStudy);
    TechniqueTake last{encounterTechnique(ExtraSector,10,0,false),Difficulty::Ultimate,Pilot::Nagi,ExtraSector,10,
                       1,-1,0,4,.5f,500.f,.4f,490.f,92.f,1.2f,1.25f};
    last.beats=last.score().authoredBeats();
    require(last.valid() && last.beats==5,"Missing the last Extra study switch");
    checkStudyReel(last);
    checkPersonalBest(saved);
    require(saved.valid() && saved.phase==3 && saved.beats==3 && saved.power==3,"Lost final vertical stroke on capture");
    require(!g.bullets.empty(),"No printed type to test collision bookmark");
    // Simulate impact from the recorded live projectile. Drop its hold and place
    // it on the pilot without destroying its actual source tag.
    auto round=g.bullets.front(); round.pos=g.player.pos; round.velocity={}; round.holdTime=0;
    g.bullets.assign(1,round); g.player.invulnerable=0; g.update(tick,{});
    require(g.canRevisitHit(),"Hit did not bookmark the shot that struck the player");
    g.update(tick,pause); g.update(tick,techniques);
    require(g.screen==Screen::Playing && g.drillIndex==0 && g.practice && g.recordScore()==0 &&
            !g.bossIntro.active() && !g.player.invulnerable,"Quick retry did not start at the lock");
    g.player.score = ExtendScoreInterval - ScorePickupValue;
    g.pickups.push_back({.pos=g.player.pos, .kind=PickupKind::Score});
    g.update(tick,{});
    require(g.player.score == ExtendScoreInterval && g.player.lives == 3,
            "A single-technique rehearsal awarded an extra ship and changed its retry condition");
    float beforeLock=0;
    while(g.enemies.front().tell.pattern!=AttackPattern::Signature && beforeLock<.5f) {
        beforeLock+=tick; g.update(tick,{});
    }
    const auto replay=g.enemies.front().tell;
    require(replay.signature.kind==original.kind && replay.signature.focus.x==original.focus.x &&
            replay.signature.focus.y==original.focus.y && replay.signature.beats==original.beats &&
            replay.signature.side==original.side && replay.duration==duration && beforeLock<.26f,
            "Drill failed to reconstruct its original warning");
    g.update(tick,techniques);
    require(g.bullets.empty() && g.player.pos.x==137 && g.player.pos.y==508 && g.bossDischarge.attack.pattern==AttackPattern::None,
            "Manual retry kept a prior bullet or changed the origin");
    int warnings=0,beats=0;
    for(int frame=0;frame<1200 && warnings<2;++frame) {
        g.player.invulnerable=1.f;
        g.update(tick,{});
        for(const auto& e:g.events) {
            if(e.kind==EventKind::EnemyShot) { require(e.signature==original.kind,"Another volley leaked into single-technique practice"); ++beats; }
            if(e.kind==EventKind::SignatureWarning) ++warnings;
        }
    }
    require(warnings==2 && beats==original.beats && g.journal.size()==1 && g.drillIndex==0,
            "Rehearsal did not start a fresh lock after the last live round");
    g.update(tick,pause); g.update(tick,back);
    require(g.screen==Screen::TechniqueSelect,"Exiting a technique did not return to the journal");
    g.update(tick,back); g.update(tick,back);
    require(g.screen==Screen::Title && g.journal.size()==1,"Leaving practice erased the journal");

    FlightRecord record;
    record.capture(g,false,8,9);
    std::stringstream stream; record.write(stream);
    FlightRecord loaded=FlightRecord::read(stream);
    require(loaded==record && loaded.journal[0]==saved,"Saved lock did not round-trip");
    // Version 1 stored the individual fountain. A matching lock in the revised
    // two-part technique is a different exercise even at the same difficulty.
    std::istringstream oldFile("9120 0 8 9 0\ndifficulties-v1 1 0 9120 0 0 0\n"
                               "techniques-v1 1\n8 1 0 4 2 3 1 9 3 0.45 520 0.45 520 98 0 1.28\n");
    auto migrated=FlightRecord::read(oldFile);
    require(migrated.journal.size()==1 && migrated.journal[0].legacy &&
            migrated.journal[0].kind==BossSignature::Spillway && migrated.bestFor(Difficulty::Normal)==9120,
            "The previous journal format lost an individual technique or score");
    auto current=migrated.journal.front();
    current.legacy=false;
    current.volley=0;
    require(current.valid(),"The live opening fountain is missing from its authored bar");
    recordTechnique(migrated.journal,current);
    std::stringstream migratedFile; migrated.write(migratedFile);
    require(migrated.journal.size()==2 && FlightRecord::read(migratedFile)==migrated,
            "Saving the revised technique replaced its legacy practice exercise");
    std::istringstream oldBar("9120 0 8 9 0\ndifficulties-v1 4 0 9120 0 0 0\n"
                              "techniques-v2 1\n8 4 0 4 2 3 1 0 3 0.45 520 0.45 520 98 0 1.28 0\n");
    auto archive=FlightRecord::read(oldBar);
    require(archive.journal.size()==1 && !archive.journal.front().fullField &&
            archive.journal.front().plan(480.f,640.f).fieldCurtain(4,0).count()==0,
            "Version 2 replay gained field columns that were absent at the recorded impact");
    auto live=archive.journal.front();
    live.fullField=true;
    require(live.plan(480.f,640.f).fieldCurtain(4,0).count()>0 && recordTechnique(archive.journal,live)==1,
            "Recording today's Ultimate technique replaced yesterday's drill");
    std::stringstream both; archive.write(both);
    require(FlightRecord::read(both)==archive,"Archived and current barrages did not survive a second save");
    std::istringstream previous("9120 0 8 9 0\ndifficulties-v1 4 0 9120 0 0 0\n"
                                "techniques-v3 1\n8 4 0 4 2 3 1 0 3 0.45 520 0.45 520 98 0 1.28 0 1\n");
    auto previousRelease=FlightRecord::read(previous);
    require(previousRelease.journal.size()==1,"A version 3 technique was lost during migration");
    auto latest=previousRelease.journal.front();
    const auto previousPlan=latest.plan(480.f,640.f);
    require(previousPlan.fieldCurtain(4,0).count()>0 && !previousPlan.crossfireEnabled &&
            signatureCrossfire(previousPlan,4,0).count()==0,"An existing full-field drill acquired new projectiles");
    latest.crossfireEnabled=true;
    require(recordTechnique(previousRelease.journal,latest)==1 && signatureCrossfire(latest.plan(480.f,640.f),4,0).count()>0,
            "A live Ultimate drill with crossing banks overwrote the archived version");
    std::stringstream upgraded; previousRelease.write(upgraded);
    require(FlightRecord::read(upgraded)==previousRelease,"Archived and current Ultimate patterns no longer replay independently");
    std::istringstream oldMargin("0 0 8 9 0\ndifficulties-v1 1 0 0 0 0 0\n"
                                 "techniques-v4 1\n11 1 0 5 3 3 1 0 3 0.45 520 0.45 520 98 0 1.28 0 1 0\n");
    auto margins=FlightRecord::read(oldMargin);
    require(margins.journal.size()==1 && !margins.journal[0].plan(480,640).revisedSteps,
            "A saved margin drill acquired the new sequence on loading");
    auto revised=margins.journal.front();
    revised.revisedSteps=true;
    require(recordTechnique(margins.journal,revised)==1 && margins.journal[0].archivedSteps() && !revised.archivedSteps(),
            "The new margin drill replaced or resembled its archived entry in the journal");
    std::stringstream savedMargins; margins.write(savedMargins);
    require(FlightRecord::read(savedMargins)==margins,"The original and revised sequences did not survive saving together");
    std::stringstream oldRead;
    oldRead<<"9120 0 8 9 0\ndifficulties-v1 1 0 9120 0 0 0\ntechniques-v5 1\n"
           <<int(BossSignature::RelayEcho)<<" 1 0 3 1 3 1 0 3 0.46 510 0.46 510 98 0 1.02 0 1 0 1\nextra-best-v1 745\n";
    auto radio=FlightRecord::read(oldRead);
    require(radio.journal.size()==1 && radio.extraBest==745 && !radio.journal[0].score().orderedPreviewCount(),
            "A previous radio recording acquired the new three-card wind-up");
    auto memory=radio.journal[0];
    memory.distinctFigures=true; memory.warning=2.26f;
    require(memory.score().orderedPreviewCount()==3 && recordTechnique(radio.journal,memory)==1,
            "The new memory drill replaced the recorded single warning");
    std::stringstream bothRadios; radio.write(bothRadios);
    require(FlightRecord::read(bothRadios)==radio,"The new journal dropped a prior warning clock on the second save");
    std::stringstream oldWax;
    oldWax<<"0 0 8 9 0\ndifficulties-v1 1 0 0 0 0 0\ntechniques-v7 1\n"
          <<int(BossSignature::WickFlame)<<" 1 0 5 3 2 1 0 2 0.5 520 0.5 520 98 0 1.28 0 1 0 1 1\n";
    auto candles=FlightRecord::read(oldWax);
    require(candles.journal.size()==1 && !candles.journal[0].score().authoredActions,
            "A v7 recording turned into a new fuse drill");
    auto fuse=candles.journal.front(); fuse.authoredActions=true;
    require(recordTechnique(candles.journal,fuse)==1,"Recording a fuse overwrote a previous wax flame");
    std::stringstream savedCandles; candles.write(savedCandles);
    require(FlightRecord::read(savedCandles)==candles,"A fuse exercise failed to preserve its geometry on save");
    std::ostringstream oldInk;
    oldInk<<"0 0 8 9 0\ndifficulties-v1 1 0 0 0 0 0\ntechniques-v8 1\n"
          <<int(BossSignature::WickFlame)<<" 1 0 5 3 2 1 0 2 0.5 520 0.5 520 98 0 1.28 0 1 0 1 1 1\n";
    std::istringstream v8(oldInk.str());
    auto oldExercise=FlightRecord::read(v8);
    require(oldExercise.journal.size()==1 && oldExercise.journal[0].plan(480.f,640.f).authoredActions &&
            !oldExercise.journal[0].plan(480.f,640.f).mobileCounter,
            "A v8 drill acquired pursuit fire without a new encounter");
    auto pursuit=oldExercise.journal[0]; pursuit.mobileCounter=true;
    require(recordTechnique(oldExercise.journal,pursuit)==1,"Pursuit training overwrote the earlier drill");
    std::stringstream savedPursuit; oldExercise.write(savedPursuit);
    require(FlightRecord::read(savedPursuit)==oldExercise,"Saving a pursuit drill changed the archived flight");
    std::stringstream v9;
    v9<<"0 0 8 9 0\ndifficulties-v1 1 0 0 0 0 0\ntechniques-v9 1\n"
      <<int(BossSignature::WickFlame)<<" 1 0 5 3 2 1 0 2 0.5 520 0.5 520 98 0 1.28 0 1 0 1 1 1 1\nextra-best-v1 912\n";
    auto archiveV9=FlightRecord::read(v9);
    require(archiveV9.journal.size()==1 && archiveV9.extraBest==912 && archiveV9.journal[0].score().mobileCounter &&
            !archiveV9.journal[0].score().fieldControl,"A v9 recording unexpectedly policed the outside of its route");
    auto newTake=archiveV9.journal.front(); newTake.fieldControl=true;
    require(recordTechnique(archiveV9.journal,newTake)==1,"Field control replaced an archived exercise");
    std::stringstream v10; archiveV9.write(v10);
    require(FlightRecord::read(v10)==archiveV9,"Field control did not round-trip alongside the archived drill");
    std::stringstream priorBanks;
    priorBanks<<"0 0 8 9 0\ndifficulties-v1 1 0 0 0 0 0\ntechniques-v10 1\n"
              <<int(BossSignature::WickFlame)<<" 1 0 5 3 2 1 0 2 0.5 520 0.5 520 98 0 1.28 0 1 0 1 1 1 1 1\n";
    auto oldBanks=FlightRecord::read(priorBanks);
    require(oldBanks.journal.size()==1 && oldBanks.journal[0].score().fieldControl &&
            !oldBanks.journal[0].score().liveAmmunition,"An archived v10 drill changed its discharge geometry");
    auto continuous=oldBanks.journal.front();
    continuous.liveAmmunition=true;
    require(recordTechnique(oldBanks.journal,continuous)==1,"A new flight replaced the v10 exercise");
    std::stringstream mixedBanks; oldBanks.write(mixedBanks);
    require(FlightRecord::read(mixedBanks)==oldBanks,"A mixed discharge journal failed to round-trip");
    std::stringstream v11;
    v11<<"0 0 8 9 0\ndifficulties-v1 1 0 0 0 0 0\ntechniques-v11 1\n"
       <<int(BossSignature::WickFlame)<<" 1 0 5 3 2 1 0 2 0.5 520 0.5 520 98 0 1.28 0 1 0 1 1 1 1 1 1\n";
    auto earlier=FlightRecord::read(v11);
    require(earlier.journal.size()==1 && earlier.journal.front().score().liveAmmunition &&
            !earlier.journal.front().score().phrasedBanks,"An old score acquired new accents");
    std::stringstream previousRelay;
    previousRelay<<"0 0 8 9 0\ndifficulties-v1 1 0 0 0 0 0\ntechniques-v12 1\n"
                 <<int(BossSignature::RelayEcho)<<" 1 0 3 1 3 1 0 2 0.5 520 0.5 520 98 0 2.26 0 1 0 1 1 1 1 1 1 1\n";
    auto relayLibrary=FlightRecord::read(previousRelay);
    require(relayLibrary.journal.size()==1 && !relayLibrary.journal.front().score().relayTrio(),
            "A v12 radio memory started firing the new three-drone reply");
    auto trio=relayLibrary.journal.front();
    trio.relayReplies=true;
    require(trio.score().relayTrio() && recordTechnique(relayLibrary.journal,trio)==1,
            "An answered wave replaced its earlier single-pin recording");
    std::stringstream relayRoundTrip; relayLibrary.write(relayRoundTrip);
    require(FlightRecord::read(relayRoundTrip)==relayLibrary,"Radio reply recording failed to round-trip");
    std::stringstream previousSeal;
    previousSeal<<"0 0 8 9 0\ndifficulties-v1 1 0 0 0 0 0\ntechniques-v13 1\n"
                <<int(BossSignature::Seal)<<" 4 0 5 1 2 1 0 2 0.5 140 0.5 14 98 0 1.0 0 1 1 1 1 1 1 1 1 1 1\n";
    auto seals=FlightRecord::read(previousSeal);
    require(seals.journal.size()==1,"An earlier high-deck seal was lost");
    const auto oldSeal=seals.journal.front().plan(480.f,640.f);
    auto ruled=seals.journal.front(); ruled.ruledSeal=true;
    const auto liveSeal=ruled.plan(480.f,640.f);
    require(!oldSeal.rulesMargin() && oldSeal.sealSight().y==140.f && !oldSeal.marginDrops(1) &&
            liveSeal.rulesMargin() && liveSeal.sealSight().y==14.f && liveSeal.focus==oldSeal.focus &&
            recordTechnique(seals.journal,ruled)==1,"A ruled seal overwrote the archived stamp or lost its pilot sight");
    std::stringstream sealRoundTrip; seals.write(sealRoundTrip);
    require(FlightRecord::read(sealRoundTrip)==seals,"The separate aimed and ceremonial positions failed to round-trip");
    std::stringstream previousRule;
    previousRule<<"0 0 8 9 0\ndifficulties-v1 1 0 0 0 0 0\ntechniques-v14 1\n"
                <<int(BossSignature::Seal)<<" 4 0 5 1 2 1 0 2 0.5 140 0.5 14 98 0 1.0 0 1 1 1 1 1 1 1 1 1 1 1\n";
    auto strokes=FlightRecord::read(previousRule);
    require(strokes.journal.size()==1,"The paired v14 stroke was lost");
    const auto pair=strokes.journal.front().plan(480.f,640.f);
    require(pair.marginDrops(1)==6 && pair.path(1,pair.ribbonCount()).velocity.y>0.f &&
            pair.path(1,pair.ribbonCount()+1).velocity.y<0.f,"A v14 exercise no longer prints its original pair");
    for(auto direction:{SealStroke::Down,SealStroke::Up}) {
        auto take=strokes.journal.front(); take.sealStroke=direction;
        require(recordTechnique(strokes.journal,take)==1,"A single-stroke exercise overwrote the archived pair");
        std::stringstream encoded; strokes.write(encoded);
        const auto savedStroke=FlightRecord::read(encoded);
        const auto playback=savedStroke.journal.at(1).plan(480.f,640.f);
        require(playback.marginDrops(1)==3 && (playback.path(1,playback.ribbonCount()).velocity.y<0.f)==
                (direction==SealStroke::Up) && savedStroke==strokes,"A v15 drill lost its actual committed stroke");
    }
    {
        auto historical=strokes.journal.at(1);
        historical.perfectRun=2;
        FlightRecord oldBook;
        oldBook.journal.push_back(historical);
        std::stringstream archive;
        oldBook.write(archive);
        auto exercises=FlightRecord::read(archive);
        require(archive.str().find("contour-v1")==std::string::npos && exercises==oldBook &&
                !historical.score().signatureBanks,"Historical streams acquired the new silhouette");
        auto next=historical;
        next.signatureBanks=true;
        next.perfectRun=0;
        require(recordTechnique(exercises.journal,next)==1 && next.score().signatureBanks &&
                exercises.journal.back().perfectRun==0,"The new silhouette overwrote an archived run");
        std::stringstream roundTrip;
        exercises.write(roundTrip);
        require(FlightRecord::read(roundTrip)==exercises,"Mixed stream rules did not survive reload");
    }
    auto arranged=earlier.journal.front(); arranged.phrasedBanks=true;
    require(recordTechnique(earlier.journal,arranged)==1,"Learning the new accents overwrote a v11 exercise");
    std::stringstream bothPhrases; earlier.write(bothPhrases);
    require(FlightRecord::read(bothPhrases)==earlier,"Two different sets of accents failed to round-trip together");
    for(bool bossStart:{false,true}) {
        Game restored; loaded.restoreSelections(restored);
        restored.pilot=Pilot::Nagi; restored.difficulty=Difficulty::Normal;
        restored.update(tick,open);
        Input tide; tide.menu.direction=3; tide.menu.practiceStart=bossStart?PracticeStart::Guardian:PracticeStart::Road;
        restored.update(tick,tide); restored.update(tick,techniques);
        Input click; click.menu.techniqueRow=0; restored.update(tick,click);
        require(restored.pilot==Pilot::Kohaku && restored.difficulty==Difficulty::Hard && restored.sector==5 &&
                restored.player.power==3 && restored.drillIndex==0,"Journal failed to restore the original loadout");
        restored.update(tick,techniques); // Manual retry, followed by a complete automatic loop.
        int locks=0;
        for(int frame=0;frame<1200 && locks<2;++frame) {
            restored.player.invulnerable=1.f;
            restored.update(tick,{});
            for(const auto& e:restored.events) if(e.kind==EventKind::SignatureWarning) ++locks;
        }
        require(locks==2,"Drill did not reach the second lock");
        restored.update(tick,pause); restored.update(tick,back); restored.update(tick,back);
        require(restored.screen==Screen::PracticeSelect && restored.practiceSector==4 &&
                restored.practicePlan.direct()==bossStart && restored.pilot==Pilot::Nagi && restored.difficulty==Difficulty::Normal,
                "Leaving a drill replaced the selected district, start point, difficulty or pilot");
        for(const auto& command:{confirm,Input{},confirm,Input{},confirm}) restored.update(tick,command);
        require(restored.screen==Screen::Playing && restored.sector==4 && restored.bossIntro.active()==bossStart,
                "The next stage practice did not start at the restored location");
    }

    // Populate both pages with real variants, preserving each flight's original loadout.
    struct Sample { BossSignature kind; int sector,phase,beats; };
    using enum BossSignature;
    constexpr std::array samples{
        Sample{Crossing,1,1,1},Sample{Crossing,1,1,2},Sample{ScissorDive,2,2,2},Sample{RelayEcho,3,1,3},
        Sample{Interference,3,2,2},Sample{Counterflow,4,1,2},Sample{Spillway,4,2,3},Sample{RoseWindow,5,2,2}
    };
    FlightRecord collection=record;
    collection.bestScores[difficultyIndex(Difficulty::Hard)]=15320;
    for(const auto& sample:samples) {
        auto t=saved;
        t.kind=sample.kind; t.sector=sample.sector; t.phase=sample.phase; t.beats=sample.beats;
        t.volley=t.kind==Crossing && t.beats==2 ? 1 : 0;
        require(t.valid(),"Invalid source data for technique pages");
        recordTechnique(collection.journal,t);
    }
    std::ostringstream encoded; collection.write(encoded);
    std::string damaged=encoded.str();
    constexpr std::string_view header="techniques-v15 9";
    const auto heading=damaged.find(header);
    require(heading!=std::string::npos,"Technique journal contains duplicate keys");
    damaged.replace(heading,header.size(),"techniques-v15 12");
    const auto insertion=damaged.find('\n',damaged.find('\n',heading)+1)+1;
    damaged.insert(insertion,"bad row\n11 1\n11 4 0 5 3 97 1 1 4 0.5 550 0.5 550 98 0 1.2\n");
    std::istringstream broken(damaged);
    const FlightRecord recovered=FlightRecord::read(broken);
    require(recovered==collection,"A damaged line consumed a later technique or damaged scores and settings");

    Game pages;
    recovered.restoreSelections(pages);
    pages.update(tick,open); pages.update(tick,techniques);
    require(pages.techniqueCursor==6 && pages.techniqueCount()==9,"Journal did not start at the selected district");
    Input previousPage,nextPage,down;
    previousPage.menu.techniquePage=-1; nextPage.menu.techniquePage=1; down.menu.direction=1;
    pages.update(tick,previousPage);
    require(pages.techniqueCursor==1,"Previous page lost the cursor's row");
    pages.update(tick,nextPage); pages.update(tick,down); pages.update(tick,down);
    require(pages.techniqueCursor==8,"Final partial page overflowed");
    for(int ordinal:{8,5,3}) {
        while(pages.techniqueCursor>ordinal) {
            Input up; up.menu.direction=-1;
            pages.update(tick,up);
        }
        const auto selected=collection.journal[pages.techniqueAt(ordinal)];
        pages.update(tick,confirm);
        require(pages.drillIndex>=0 && pages.journal[pages.drillIndex]==selected && pages.sector==selected.sector &&
                pages.bossPhase==selected.phase && pages.pilot==selected.pilot,"Cursor launched another encounter");
        pages.update(tick,pause); pages.update(tick,back);
        require(pages.techniqueCursor==ordinal && pages.screen==Screen::TechniqueSelect,"Retry exit lost pagination");
    }
    for(const auto& size:{std::pair{1280,720},std::pair{540,720}}) {
        const auto hit=[&](MenuButton b,Screen s,int rows) {
            const auto view=s==Screen::TechniqueSelect?journalLayout(size.first,size.second).view:
                                                      practiceLayout(size.first,size.second).view;
            return menuAt(s,int(view.x+view.scale*(b.x+b.width/2)),int(view.y+view.scale*(b.y+b.height/2)),
                          size.first,size.second,true,true,rows);
        };
        require(hit(JournalButton,Screen::PracticeSelect,1)==MenuCommand::OpenTechniques &&
                hit(journalRow(1),Screen::TechniqueSelect,1)==MenuCommand::Technique1 &&
                hit(journalRow(2),Screen::TechniqueSelect,1)==MenuCommand::None,"Journal hit boxes exposed an empty row");
    }
}
} // namespace neon::technique_practice_tests
