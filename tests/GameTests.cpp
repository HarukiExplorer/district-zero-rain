#include "Game.hpp"
#include "CombatAudio.hpp"
#include "BarrageLight.hpp"
#include "MidbossExit.hpp"
#include "WarningStroke.hpp"
#include "ExtraFlightChecks.hpp"
#include "ExpressChecks.hpp"
#include "DistrictContinueChecks.hpp"
#include "ListeningRoomChecks.hpp"
#include "ArcadeChecks.hpp"
#include "CampaignDialogue.hpp"
#include "BossPatternTests.hpp"
#include "BossHealthChecks.hpp"
#include "DistrictBatteryChecks.hpp"
#include "HalfBarChecks.hpp"
#include "EncoreEncounterChecks.hpp"
#include "DrawnResizeChecks.hpp"
#include "RailWingEncoreChecks.hpp"
#include "SpireTideEncoreChecks.hpp"
#include "ObservatoryBarrageChecks.hpp"
#include "SignatureCounterChecks.hpp"
#include "ObservatoryNormalChecks.hpp"
#include "CathedralEncoreChecks.hpp"
#include "CathedralPressChecks.hpp"
#include "RailActionChecks.hpp"
#include "InterceptionJournalChecks.hpp"
#include "PhaseSealChecks.hpp"
#include "BossSignatureChecks.hpp"
#include "HoundTideChecks.hpp"
#include "LateBarrageChecks.hpp"
#include "DifficultyCombatChecks.hpp"
#include "FlightRecordChecks.hpp"
#include "LanguageChecks.hpp"
#include "FlightControlsChecks.hpp"
#include "FlightPacingChecks.hpp"
#include "DistrictStreetChecks.hpp"
#include "FlightTrainingChecks.hpp"
#include "RelayCourseChecks.hpp"
#include "TestFlightChecks.hpp"
#include "RadioChecks.hpp"
#include "ReentryChecks.hpp"
#include "EncounterPracticeChecks.hpp"
#include "RainCollectionChecks.hpp"
#include "WingVolleyChecks.hpp"
#include "ContactReviewChecks.hpp"
#include "IntermissionChecks.hpp"
#include "RescueChecks.hpp"
#include "PracticeReturnChecks.hpp"
#include "FlightReportChecks.hpp"
#include "DistrictBosses.hpp"
#include "Music.hpp"
#include "MusicLoop.hpp"
#include "MusicTransitionChecks.hpp"
#include "MenuChecks.hpp"
#include "MidbossChecks.hpp"
#include "PilotPreviewChecks.hpp"
#include "InterceptorWake.hpp"
#include "SpriteAtlas.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
using namespace neon;
constexpr float Tick = 1.0f / 60.0f;
constexpr float WideTestField = FieldHeight * 16.0f / 9.0f;
// Includes all five approaches, radio handoffs and the longer late guardian duels.
constexpr int CampaignTickLimit = 2700 * 60;
constexpr std::array<music::Track, FinalSector> RoadThemes{
    music::OldQuarter, music::Viaduct, music::RelayDistrict, music::Tideworks, music::Cathedral
};
constexpr std::array<music::Track, FinalSector> BossThemes{
    music::BossOldQuarter, music::BossViaduct, music::BossRelay, music::BossTideworks, music::BossCathedral
};

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

void checkCombatAudio() {
    audio::GunCycle guns;
    require(guns.fire(11)==0, "A fresh weapon skipped the ignition");
    unsigned previous=0;
    std::array<int,5> counts{};
    for (int i=0; i<36; ++i) {
        guns.advance(.14f);
        const auto take=guns.fire(11);
        require(take>0 && take<counts.size() && take!=previous, "Repeated or lost a sustained shot");
        ++counts[take];
        previous=take;
    }
    require(counts==std::array{0,9,9,9,9}, "One barrel dominated the sustained phrase");
    require(guns.fire(12)==0 && guns.fire(12)!=0, "A focus switch resumed the wrong stroke");
    guns.advance(.3f);
    require(guns.fire(12)==0, "A fresh burst resumed on a quiet stroke");
    audio::Alternates material;
    unsigned last=3;
    for(int i=0; i<32; ++i) {
        const auto surface=material.next();
        require(surface<3 && surface!=last, "Contact repeated the same strike");
        last=surface;
    }
    require(audio::depth({110,140},{110,140})==0.f &&
            audio::depth({110,340},{110,140})<audio::depth({110,540},{110,140}) &&
            audio::depth({0,0},{480,610})==1.f, "Distance response was unbounded or reversed");
    using Pass=audio::Pass;
    require(audio::passing(-.5f,180.f)==Pass::Left && audio::passing(.5f,180.f)==Pass::Right &&
            audio::passing(-.5f,320.f)==Pass::FastLeft && audio::passing(.5f,320.f)==Pass::FastRight &&
            audio::passing(.02f,320.f)==Pass::Overhead && audio::passing(-.02f,130.f)==Pass::Centre,
            "Near misses lost direction or relative speed");

    Event event{.kind=EventKind::Graze, .pos={FieldWidth - 8.f, 300.f}, .impactAngle=3.141593f};
    const auto side = [&] { return audio::pan(event, FieldWidth, Pilot::Shion); };
    require(side() < -.5f, "A graze on the left sounded right at the boundary");
    event.impactAngle = 0.f;
    require(side() > .5f, "The other side of the cockpit sounded the same");
    event.kind = EventKind::ShotImpact;
    const float hit = side();
    event.pos.x = 8.f;
    require(hit > .3f && std::abs(side() + hit) < .001f, "Mirrored hits lost their position");
    event.kind = EventKind::BombStrike;
    require(side() < 0.f && audio::pan(event, FieldWidth, Pilot::Kohaku) == 0.f,
            "The paired wings and the single lock shared the same point source");
    event.kind = EventKind::SignatureWarning;
    require(side() == 0.f, "The attack warning moved out of the centre");

    audio::ImpactEnvelope mix;
    mix.foreground();
    const float volley = mix.target(false, 10);
    require(volley > .50f && volley < .57f && mix.target(true,0)==.72f &&
            std::abs(mix.target(false,5)-(.72f+volley)*.5f)<.001f,
            "A volley masked the music or ignored the effects slider");
    for(int i=0;i<20;++i) {
        mix.advance(.16f);
        require(mix.target(false,10)==volley, "Music pumped between shots");
        mix.foreground();
    }
    mix.advance(.44f);
    require(std::abs(mix.target(false,10)-(.72f+volley)*.5f)<.001f, "Uneven return after a burst");
    mix.advance(.21f);
    require(mix.target(false,10)==.72f, "Stop firing left the score attenuated");
    mix.trigger(.30f, 1.f);
    mix.advance(.2f);
    mix.foreground();
    const float floor = mix.target(false, 10);
    require(floor > .27f && floor < .34f && mix.target(true, 0) == .72f,
            "The impact silenced the score or remained active with effects off");
    mix.trigger(.14f, .84f);
    require(mix.target(true, 10) == floor, "A second hit knocked the score level down again");
    mix.advance(.35f);
    require(mix.target(false, 10) > floor && mix.target(false, 10) < .72f, "Abrupt score recovery");
    mix.advance(.30f);
    require(mix.target(false, 10) == .72f && std::abs(mix.target(true, 10) - .50f) < .001f,
            "The score or the alert gate failed to return after the tail");
}

void checkProjectileFilters(const std::vector<std::uint8_t>& atlas) {
    require(atlas.size()==art::Width*art::Height*4u,"Sprite atlas dimensions changed without the upload");
    std::vector<bool> used(art::Width*art::Height);
    for(int id=art::FirstProjectile;id<art::Count;++id) {
        const auto tile=static_cast<art::Tile>(id);
        float fullCoverage=0.f;
        for(const auto lens:art::lenses) {
            const auto p=art::patch(tile,lens.side/1.5f);
            require(p.side==lens.side && p.x>0 && p.y>art::BaseHeight &&
                    p.x+p.side<art::Width && p.y+p.side<art::Height,"Round sampled outside the atlas");
            int coverage=0;
            for(int y=-1;y<=p.side;++y) for(int x=-1;x<=p.side;++x) {
                const int at=(p.y+y)*art::Width+p.x+x;
                require(!used[at],"Round palettes share texels or gutters");
                used[at]=true;
                const auto alpha=atlas[4*at+3];
                if(x<0||y<0||x==p.side||y==p.side) require(alpha==0,"Adjacent palettes bleed at an edge");
                else {
                    if(std::abs(x+.5f-p.side*.5f)<1 && std::abs(y+.5f-p.side*.5f)<1)
                        require(alpha==255,"A live round lost its centre");
                    coverage+=alpha;
                }
            }
            const float filled=coverage/(255.f*p.side*p.side);
            if(!fullCoverage) fullCoverage=filled;
            require(filled>.35f && std::abs(filled-fullCoverage)<.002f,"Zoom changed a projectile's coverage");
        }
    }
}

void checkShieldGlass() {
    const auto pixels=art::pixels();
    checkProjectileFilters(pixels);
    const auto alpha=[&](art::Tile tile,int dx,int dy) {
        const int x=(int(tile)%art::Columns)*art::Cell+art::Cell/2+dx;
        const int y=(int(tile)/art::Columns)*art::Cell+art::Cell/2+dy;
        return pixels.at((y*art::Columns*art::Cell+x)*4+3);
    };
    const int wave=int(art::RimRadius*art::Cell*.5f);
    require(alpha(art::Pressure,0,0)==0 && alpha(art::Pressure,wave,0)>180 &&
            alpha(art::Bloom,0,0)==0 && alpha(art::Bloom,43,0)>110,
            "The impact glass covered its target or lost the pressure edge");
    require(alpha(art::Oscillation,0,0)==0 && alpha(art::Oscillation,0,37)>180 &&
            alpha(art::Oscillation,46,0)>180 && alpha(art::Oscillation,-47,0)>180 &&
            alpha(art::Diffraction,0,0)>230 && alpha(art::Diffraction,22,22)==0,
            "A standing wave lost a contact or a flare filled the negative space");
    require(alpha(art::SplitCrest,0,0)==0 && alpha(art::SplitCrest,16,11)>160 &&
            alpha(art::SplitCrest,-17,11)==alpha(art::SplitCrest,16,11) &&
            alpha(art::GlassLeaf,38,0)>180 && alpha(art::GlassLeaf,0,42)==0 &&
            alpha(art::GlassLeaf,-45,-40)==0 && art::BaseHeight==4*art::Cell,
            "A split left a live centre or a shield plate lost its milled edge");
    const int graze=int(art::GrazeRadius*art::Cell*.5f);
    require(alpha(art::GrazeLens,0,0)==0 && alpha(art::GrazeLens,graze-2,0)>220 &&
            alpha(art::GrazeLens,graze+5,0)==0 && alpha(art::WingMark,0,0)>220,
            "Focus meter lost its graze band or obstructed the hit dot");
    const int edge=int(art::ShieldRadius*art::Cell*.5f);
    require(alpha(art::ShieldGlass,0,0)==0 && alpha(art::ShieldGlass,edge,0)>180 &&
            alpha(art::ShieldGlass,0,edge)==0, "Shield obscured the hub or lost its six seams");
    require(alpha(art::ShieldLip,edge,0)>180 && alpha(art::ShieldLip,-edge,0)==0 &&
            alpha(art::ShieldLip,0,edge)==0, "A shield timing sector lit another bank");
}

void checkDistrictBulletShells() {
    const auto brightness=[](unsigned rgba) {
        return (54*((rgba>>24)&255)+183*((rgba>>16)&255)+19*((rgba>>8)&255))/256;
    };
    for(int district=1;district<=6;++district) {
        for(auto kind:{BulletKind::Orb,BulletKind::Diamond,BulletKind::Needle}) {
            const auto tile=art::projectileTile(kind,BossSignature::None,0,false,district);
            const auto core=art::projectilePixel(tile,0.f,0.f);
            const auto rim=art::projectilePixel(tile,0.f,.86f);
            require(art::projectileTileInk(tile)==art::districtInk(kind,district),
                    "The shell and its district's gun lamp disagree");
            require((core&255)==255 && (rim&255)==255 && brightness(core)>brightness(rim)+140,
                    "A district bullet lost the luminous core or dark outline that separates overlapping banks");
            require(art::projectilePixel(tile,0.f,1.1f)==0,"A district bullet paints outside its outline");
            if(kind==BulletKind::Needle) {
                // Positive local Y follows the projectile velocity.
                require(art::projectilePixel(tile,.49f,.68f)==0 &&
                        (art::projectilePixel(tile,.49f,-.68f)&255)==255,
                        "Needle nose and tail no longer point along the flight path");
            }
        }
    }
    for(auto kind:{BulletKind::Orb,BulletKind::Needle,BulletKind::Diamond}) {
        const auto tile=art::projectileTile(kind,BossSignature::BlockToken,0);
        const auto centre=art::projectilePixel(tile,0.f,0.f);
        const auto edge=art::projectilePixel(tile,0.f,-.85f);
        require(brightness(centre)>brightness(edge)+160 && (centre&255)==255 && (edge&255)==255,
                "A train rivet lost its bright core or dark joint");
        if(kind==BulletKind::Diamond)
            require(art::projectilePixel(tile,.64f,.62f)==0 && (art::projectilePixel(tile,.64f,-.62f)&255)==255,
                    "The cab must point in the direction of the passing train");
    }
    static_assert(art::RelayBands>=5);
    for(unsigned relayId=1;relayId<=art::RelayBands;++relayId) {
        const auto& mark=art::stamps[art::bandIndex(relayId)];
        for(unsigned n=1;n<relayId;++n) {
            const auto& other=art::stamps[art::bandIndex(n)];
            int differences=0;
            for(int y=-6;y<=6;++y) for(int x=-6;x<=6;++x)
                differences+=art::printedBand(x*.1f,y*.1f,mark)!=art::printedBand(x*.1f,y*.1f,other);
            require(differences>=12 && mark.shell!=other.shell && mark.trim!=other.trim,
                    "Simultaneous transmitters need distinct dies even without their colour");
        }
        const auto carrier=art::projectileTile(BulletKind::Orb,BossSignature::None,relayId);
        const auto response=art::projectileTile(BulletKind::Diamond,BossSignature::None,relayId);
        require(art::projectileTileInk(carrier)==art::relayBody(relayId) &&
                art::projectileTileInk(response)==art::relayTrim(relayId) &&
                art::projectileTileInk(carrier)!=art::projectileTileInk(response),
                "The two interleaved relay contours lost their separate inks");
    }
}

void checkMusicLoopMetadata() {
    std::array<std::uint8_t, music::LoopHeaderBytes> header{};
    std::copy_n("fLaC", 4, header.begin());
    header[7] = 34;
    header[18] = 0x0a; // 44100 Hz in STREAMINFO's 20-bit sample rate field.
    header[19] = 0xc4;
    header[20] = 0x40;
    header[24] = 0x20; // 8192 source frames
    header[42] = 0x82; // APPLICATION can be the last metadata block.
    header[45] = 16;
    std::copy_n("DZRL", 4, header.begin() + 46);
    header[52] = 4; // [1024, 4096), with a 64-frame crossfade
    header[56] = 16;
    header[61] = 64;
    const auto loop = music::readLoopPoints(header);
    require(loop && loop->sampleRate == 44100 && loop->begin == 1024 && loop->end == 4096,
            "Mastered FLAC loop does not match native sample frames");
    require(!music::readLoopPoints(std::span{header}.first(60)), "Truncated metadata created a loop");
    header[56] = 33;
    require(!music::readLoopPoints(header), "Loop wraps beyond the end of the recording");
    header[56] = 16;
    header[46] = 'X';
    require(!music::readLoopPoints(header), "An unrelated FLAC block enabled custom looping");
}

void readPrologue(Game& game) {
    require(game.screen == Screen::Prologue && game.scene() == PrologueScene && game.dialogueLine == 0,
            "A new campaign did not open at the station");
    const auto pilot = game.pilot;
    const auto difficulty = game.difficulty;
    const auto flightTime = game.elapsed, sectorTime = game.sectorTime;
    const auto pages = dialogueFor(game.scene(), game.story);
    require(!pages.empty() && music::selectedTrack(game) == music::CelticDanmaku, "The station opening lost its text or title music");
    Input next{};
    next.advance = true;
    for (int page = 0; page < static_cast<int>(pages.size()); ++page) {
        const auto line = pilotDialogueLine(PrologueScene, game.story, pilot, page);
        const auto cast = dialogueCast(PrologueScene, game.story, pilot, page);
        require(line.speaker == Speaker::Nagi && !line.text.empty() && cast.protagonist == Speaker::Nagi &&
                !cast.ally && !cast.opponent, "The station memory changed its narrator or opened an enemy channel");
        game.update(Tick, {});
        game.update(Tick, next);
        require(game.screen == Screen::Prologue && game.dialogueLine == page && game.dialogueAge >= revealSeconds(line.text) &&
                game.events.size() == 1 && game.events.front().kind == EventKind::DialogueAdvance && game.events.front().value == 0,
                "The first press did not finish the station line in place");
        game.update(Tick, next);
        require(game.screen == Screen::Prologue && game.dialogueLine == page && game.events.empty() &&
                game.elapsed == flightTime && game.sectorTime == sectorTime, "Holding advance skipped the station page or started flight");
        game.update(Tick, {});
        game.update(Tick, next);
        if (page + 1 < static_cast<int>(pages.size()))
            require(game.screen == Screen::Prologue && game.dialogueLine == page + 1 && game.dialogueAge == 0.f &&
                    game.events.size() == 1 && game.events.front().kind == EventKind::DialogueAdvance && game.events.front().value == 1,
                    "The second press failed to turn exactly one station page");
    }
    require(game.screen == Screen::Playing && !game.practice && game.sector == 1 && game.pilot == pilot &&
            game.difficulty == difficulty && game.elapsed == 0.f && game.sectorTime == 0.f &&
            game.events.size() == 1 && game.events.front().kind == EventKind::Start && music::selectedTrack(game) == RoadThemes[0],
            "The station did not hand the selected pilot and difficulty to a fresh Old Quarter flight");
}

void start(Game& game) {
    Input input{};
    input.start = true;
    const bool newFlight = game.screen == Screen::Title || game.screen == Screen::PracticeSelect;
    const bool opensPrologue = game.screen == Screen::Title || (game.screen == Screen::PilotSelect && !game.practice);
    game.update(Tick, {});
    game.update(Tick, input);
    if (newFlight) {
        require(game.screen == Screen::DifficultySelect, "A new sortie skipped difficulty selection");
        game.update(Tick, {});
        game.update(Tick, input);
        require(game.screen == Screen::PilotSelect, "A new sortie skipped pilot selection");
        game.update(Tick, {});
        game.update(Tick, input);
    }
    if (opensPrologue) readPrologue(game);
}

int countEvent(const Game& game, EventKind kind) {
    return static_cast<int>(std::count_if(game.events.begin(), game.events.end(),
        [kind](const Event& e) { return e.kind == kind; }));
}

void requireSameFlightPose(const BossIntro& actual, const BossIntro& expected, const char* message) {
    require(std::abs(actual.cameraBlend() - expected.cameraBlend()) < .00001f &&
            std::abs(actual.shotProgress() - expected.shotProgress()) < .00001f &&
            std::abs(actual.flightDistance() - expected.flightDistance()) < .001f &&
            std::abs(actual.flightSpeed() - expected.flightSpeed()) < .001f &&
            std::abs(actual.bossY() - expected.bossY()) < .001f &&
            std::abs(actual.bossVisibility() - expected.bossVisibility()) < .00001f, message);
}

bool hasRadioBoss(const Game& game) {
    const bool mid = game.midbossActive();
    const auto& craft = mid ? midbossFor(game.sector) : bossFor(game.sector);
    return game.enemies.size() == 1 && game.enemies.front().kind == (mid ? EnemyKind::Midboss : EnemyKind::Boss) &&
           game.enemies.front().hp == craft.phaseHp(1) && game.enemies.front().tell.pattern == AttackPattern::None;
}

void readBriefing(Game& game) {
    require(game.screen == Screen::Dialogue && game.dialogueLine == 0, "Conversation did not open on its first line");
    const auto lines = dialogueFor(game.scene(), game.story);
    require(!lines.empty(), "Sector briefing has no lines");
    const Game before = game;
    const auto radioTheme = music::selectedTrack(game);
    if (!game.epilogue)
        require(radioTheme == RoadThemes.at(game.sector - 1), "The approaching boss interrupted the radio's road theme");
    Input pilotInput{};
    pilotInput.moveX = 1.0f;
    pilotInput.fire = pilotInput.focus = pilotInput.bomb = true;
    Input next{};
    next.advance = true;
    BossIntro expected;
    for (std::size_t line = 0; line < lines.size(); ++line) {
        require(!lines[line].text.empty() && !speakerName(lines[line].speaker).empty(), "Briefing has a blank line or speaker");
        // Wait a different amount on each line, including longer than the entire radio window.
        for (std::size_t n = 0; n < 20 + line; ++n) game.update(0.25f, pilotInput);
        require(music::selectedTrack(game) == radioTheme, "The score changed while the pilot was reading");
        require(game.screen == Screen::Dialogue && game.dialogueLine == static_cast<int>(line),
                "Waiting or using a combat control dismissed a line");
        require(!game.bossIntro.active() && game.bossIntro.cameraBlend() == (before.epilogue ? 0.f : 1.f) &&
                (before.epilogue ? game.bossIntro.flightSpeed() == 0.f : game.bossIntro.flightSpeed() > 0.f),
                "Reading did not hold the correct view and flight speed for this conversation");
        require(game.elapsed == before.elapsed && game.sectorTime == before.sectorTime &&
                game.story.carriageVoice == before.story.carriageVoice && game.story.gateLink == before.story.gateLink &&
                game.player.pos.x == before.player.pos.x && game.player.pos.y == before.player.pos.y &&
                game.player.score == before.player.score && game.player.bombs == before.player.bombs &&
                game.shots.empty() && game.bullets.empty() &&
                (before.epilogue ? game.enemies.empty() : hasRadioBoss(game)),
                "Game advanced or consumed player resources while reading a briefing");
        expected = game.bossIntro;
        if (!before.epilogue) expected.updateDialogue(Tick);
        game.update(Tick, next);
        if (line + 1 < lines.size()) {
            for (int hold = 0; hold < 12; ++hold) {
                if (!before.epilogue) expected.updateDialogue(Tick);
                game.update(Tick, next);
            }
            require(game.screen == Screen::Dialogue && game.dialogueLine == static_cast<int>(line + 1),
                    "A held advance skipped over another line");
            requireSameFlightPose(game.bossIntro, expected, "A speaker change interrupted the flight");
        }
    }
    if (before.epilogue) {
        bool victoryEvent = false;
        for (const Event& event : game.events) victoryEvent |= event.kind == EventKind::Victory;
        require(game.screen == Screen::Victory && !game.bossIntro.active() && victoryEvent && game.elapsed == before.elapsed,
                "Acknowledging the last closing line did not open the result screen");
        require(music::selectedTrack(game) == radioTheme, "Victory interrupted the epilogue music");
        return;
    }
    const int finalPhase = before.midbossActive() ? 0 : 1;
    require(game.screen == Screen::Playing && game.sector == before.sector && game.elapsed == before.elapsed &&
            game.sectorTime == before.sectorTime && game.midbossActive() == before.midbossActive() &&
            game.bossPhase == finalPhase && countEvent(game, EventKind::BossPhase) == finalPhase &&
            game.bossIntro.active() && game.bossIntro.progress() == 0.f &&
            hasRadioBoss(game),
            "Closing the conversation did not start the speaking pilot's craft at full health");
    requireSameFlightPose(game.bossIntro, expected, "The final line cut to a different view before the return");
    const auto combatTheme = before.midbossActive() ? radioTheme : BossThemes.at(game.sector - 1);
    require(music::selectedTrack(game) == combatTheme, "Radio handoff selected the wrong encounter music");
}

bool atEndOfApproach(const Game& game) {
    return !game.withdrawing && game.sectorTime >= SectorDuration &&
           game.sectorTime < SectorDuration + WithdrawalLimit + 2 * Tick;
}

void approachBoss(Game& game) {
    game.sectorTime = SectorDuration - Tick * .5f;
    game.update(Tick, {});
    require(game.screen == Screen::Dialogue && !game.epilogue && game.bossPhase == 0 &&
            hasRadioBoss(game) && game.bossIntro.bossVisibility() == 0.f && game.shots.empty() && game.bullets.empty(),
            "The radio did not open with the boss waiting beyond the visible street");
}

void checkStoryBranches() {
    static_assert(std::size(dialogue::reports)==ExtraSector);
    for (int sector=1; sector<=ExtraSector; ++sector) {
        const auto& report=dialogue::reports[sector-1];
        require(midbossSpeakerSector(report.afterMidboss.speaker)==sector && !report.afterMidboss.text.empty(),
                "The returning transmission must come from the midboss just encountered");
        for (const auto& reply:report.afterBoss)
            require(!reply.name.empty() && !reply.text.empty(), "A stage result lost a speaker or their reply");
    }
    constexpr std::array<StoryState, 4> routes{{{}, {true, false}, {false, true}, {true, true}}};
    for (std::size_t i = 0; i < routes.size(); ++i) {
        const auto ending = endingFor(routes[i]);
        require(!ending.title.empty() && !ending.first.empty() && !ending.second.empty(), "A route lost part of its ending");
        for (auto pilot : {Pilot::Nagi, Pilot::Kohaku, Pilot::Shion}) {
            const auto lines = dialogueFor(EpilogueScene, routes[i]);
            for (int n = 0; n < static_cast<int>(lines.size()); ++n) {
                const auto voice = pilotDialogueLine(EpilogueScene, routes[i], pilot, n).speaker;
                const auto cast = dialogueCast(EpilogueScene, routes[i], pilot, n);
                require(!cast.opponent && speakerName(cast.protagonist) == pilotInfo(pilot).name &&
                        (voice == cast.protagonist || voice == cast.ally), "Closing call put crew on the enemy channel");
            }
        }
        for (int sector = 1; sector <= FinalSector; ++sector) {
            for (const auto scene : {midbossScene(sector), sector}) {
                const bool mid = scene != sector;
                const auto lines = dialogueFor(scene, routes[i]);
                const auto& craft = mid ? midbossFor(sector) : bossFor(sector);
                require(!craft.pilotName.empty() && craft.pilotName != craft.name && lines.size() >= 3,
                        "Every encounter needs an opposing pilot, their craft and an exchange");
                const auto first = lines.front();
                require((mid ? midbossSpeakerSector(first.speaker) : bossSpeakerSector(first.speaker)) == sector &&
                        first.text.find(craft.pilotName) != std::string_view::npos &&
                        first.text.find(craft.name) != std::string_view::npos,
                        "Opening transmission did not identify the approaching pilot and craft");
                require(lines.back().speaker == first.speaker, "Opposing pilot did not close the channel before combat");
                for (const auto pilot : {Pilot::Nagi, Pilot::Kohaku, Pilot::Shion}) {
                    const auto reply = pilotDialogueLine(scene, routes[i], pilot, 1);
                    require(speakerName(reply.speaker) == pilotInfo(pilot).name && !reply.text.empty(),
                            "The pilot at the controls did not answer the opposing pilot");
                    for (int n = 0; n < static_cast<int>(lines.size()); ++n) {
                        const auto actual = pilotDialogueLine(scene, routes[i], pilot, n);
                        const auto cast = dialogueCast(scene, routes[i], pilot, n);
                        require(speakerName(cast.protagonist) == pilotInfo(pilot).name && cast.opponent == first.speaker &&
                                (actual.speaker == cast.protagonist || actual.speaker == cast.ally || actual.speaker == cast.opponent),
                                "A caller displaced the selected pilot or the opposing craft's pilot");
                        require(!actual.text.empty() && !speakerName(actual.speaker).empty(), "Blank radio channel");
                        if (bossSpeakerSector(actual.speaker) || midbossSpeakerSector(actual.speaker))
                            require(actual.speaker == first.speaker, "Radio connected a different enemy pilot");
                    }
                }
            }
        }
        for (std::size_t j = 0; j < i; ++j) {
            for (int sector = 1; sector <= FinalSector; ++sector) {
                const auto a = dialogueFor(sector, routes[i]), b = dialogueFor(sector, routes[j]);
                const bool sameScript = std::equal(a.begin(), a.end(), b.begin(), b.end(), [](auto x, auto y) {
                    return x.speaker == y.speaker && x.text == y.text;
                });
                const bool shared = sector == 1 || (sector <= 3 && routes[i].carriageVoice == routes[j].carriageVoice);
                require(sameScript == shared, "Briefing lost a story branch or introduced an outcome ahead of time");
                require((a.back().text == b.back().text) == shared,
                        "Received evidence did not change the district guardian's own decision");
                const auto aMid = dialogueFor(midbossScene(sector), routes[i]), bMid = dialogueFor(midbossScene(sector), routes[j]);
                const bool sameVoices = routes[i].carriageVoice == routes[j].carriageVoice;
                const bool sameGate = routes[i].gateLink == routes[j].gateLink;
                const bool sharedMid = sector == 1 || ((sector == 2 || sector == 3) && sameVoices) ||
                                       (sector == 4 && sameGate) || (sector == 5 && sameVoices && sameGate);
                require(std::equal(aMid.begin(), aMid.end(), bMid.begin(), bMid.end(), [](auto x, auto y) {
                    return x.speaker == y.speaker && x.text == y.text;
                }) == sharedMid, "Midboss conversation anticipated a signal or ignored its outcome");
                require((aMid.back().text == bMid.back().text) == sharedMid,
                        "The interceptor pilot's decision ignored the evidence available at the encounter");
            }
            const auto other = endingFor(routes[j]);
            require(ending.title != other.title || ending.first != other.first || ending.second != other.second,
                    "Two distinct signal outcomes produced identical endings");
        }
    }
}

void checkDialogueReveal() {
    Game game;
    start(game);
    approachBoss(game);
    const auto lines = dialogueFor(game.scene());
    require(lines.size() >= 2 && revealSeconds(lines[0].text) > 0.5f, "Opening line is too short to test its reveal");
    Input next{};
    next.advance = true;
    game.update(Tick, {});
    game.update(Tick, next);
    require(game.screen == Screen::Dialogue && game.dialogueLine == 0 &&
            game.dialogueAge >= revealSeconds(lines[0].text), "An early press did not show the whole line first");
    require(game.events.size() == 1 && game.events.front().kind == EventKind::DialogueAdvance && game.events.front().value == 0,
            "Completing a line did not sound the radio key once");
    game.update(Tick, {});
    require(game.events.empty(), "The radio key sounded while the pilot was only reading");
    game.update(Tick, next);
    require(game.dialogueLine == 1 && game.dialogueAge == 0.0f, "A press on a fully shown line did not move on");
    require(game.events.size() == 1 && game.events.front().kind == EventKind::DialogueAdvance && game.events.front().value == 1,
            "Turning to the next line did not sound the radio key once");
    while (game.screen == Screen::Dialogue) {
        game.update(Tick, {});
        game.update(Tick, next);
    }
    require(countEvent(game, EventKind::DialogueAdvance) == 0, "Closing the channel sounded the page key over the launch");
    require(characterCount("凪、") == 2 && characterCount("ab") == 2, "Character count did not follow UTF-8 characters");
}

void checkRadioCameraEntry() {
    Game game;
    game.startPractice(3);
    approachBoss(game);
    require(game.bossIntro.cameraBlend() == 0.f && game.bossIntro.flightSpeed() == 0.f &&
            game.bossIntro.flightDistance() == 0.f, "Radio opened from a different street or view");
    const Enemy& boss = game.enemies.front();
    const float initialY = boss.pos.y;
    bool sawDistantBoss = false;
    for (int frame = 0; frame < 180; ++frame) {
        const BossIntro prior = game.bossIntro;
        game.update(Tick, {});
        const auto& flight = game.bossIntro;
        const float rise = flight.cameraBlend() - prior.cameraBlend();
        const float speedFromTravel = (flight.flightDistance() - prior.flightDistance()) / Tick;
        require(rise >= 0.f && rise < .04f && game.screen == Screen::Dialogue && !flight.active() &&
                hasRadioBoss(game) && game.bullets.empty(), "The camera cut, reversed or launched combat mid-conversation");
        require(speedFromTravel >= -.001f &&
                std::abs(speedFromTravel - (prior.flightSpeed() + flight.flightSpeed()) * .5f) < .3f,
                "The city's travel does not match the interceptor's airspeed on approach");
        require(boss.pos.y == flight.bossY() && boss.pos.y >= prior.bossY() &&
                flight.bossVisibility() >= prior.bossVisibility(), "The distant boss jumped back on approach");
        if (!sawDistantBoss && flight.bossVisibility() > 0.f) {
            require(flight.cameraBlend() > .50f && flight.cameraBlend() < 1.f && boss.pos.y < -850.f,
                    "The boss did not emerge in the distance as the view tilted");
            sawDistantBoss = true;
        }
    }
    require(sawDistantBoss && game.bossIntro.bossVisibility() == 1.f &&
            game.bossIntro.cameraBlend() == 1.f && game.bossIntro.flightSpeed() > 40.f &&
            boss.pos.y > initialY + 600.f, "The radio chase did not bring the boss up the moving street");
    const auto held = game.bossIntro;
    for (int tick = 0; tick < 240; ++tick) game.update(.25f, {});
    require(game.bossIntro.cameraBlend() == held.cameraBlend() && game.bossIntro.shotProgress() == held.shotProgress() &&
            std::abs(game.bossIntro.flightDistance() - held.flightDistance() - 60.0 * held.flightSpeed()) < .01 &&
            boss.pos.y < 0.f && game.bullets.empty(), "Reading one line for a minute stopped the chase or opened combat");
    BossIntro longRead = held;
    longRead.updateDialogue(86400.f);
    const double previous = longRead.flightDistance();
    longRead.updateDialogue(Tick);
    require(std::abs(longRead.flightDistance() - previous - Tick * held.flightSpeed()) < .001,
            "A long radio call lost sub-frame ground travel");
}

void checkEarlyRadioReturn() {
    Input next{};
    next.advance = true;
    for (const int entryFrames : {0, 24, 100}) {
        Game game;
        game.startPractice(2);
        approachBoss(game);
        for (int i = 0; i < entryFrames; ++i) game.update(Tick, {});
        const auto reading = game.bossIntro;
        if (entryFrames == 24)
            require(reading.cameraBlend() > 0.f && reading.cameraBlend() < 1.f && reading.flightSpeed() > 0.f,
                    "The rapid-read case missed the transition into the radio view");
        // Two edges on each line can reveal and acknowledge it without advancing the camera clock.
        const auto lines = dialogueFor(game.scene(), game.story);
        for (std::size_t presses = 0; presses < 2 * lines.size() && game.screen == Screen::Dialogue; ++presses) {
            game.update(0.f, {});
            game.update(0.f, next);
            requireSameFlightPose(game.bossIntro, reading, "Advancing text teleported the camera, street or airframe");
        }
        require(game.screen == Screen::Playing && game.bossIntro.active() && game.enemies.size() == 1,
                "Fast dialogue did not enter the camera return");
        Game withSkip = game;
        for (auto* run : {&game, &withSkip}) {
            for (int i = 0; i < 100 && run->bossIntro.active(); ++i) {
                const BossIntro before = run->bossIntro;
                if (run == &withSkip && i == 3) {
                    run->update(0.f, next);
                    requireSameFlightPose(run->bossIntro, before, "Skipping a moving return jumped the view or airspeed");
                }
                run->update(Tick, {});
                const auto& flight = run->bossIntro;
                const float speedFromTravel = (flight.flightDistance() - before.flightDistance()) / Tick;
                require(flight.cameraBlend() <= before.cameraBlend() + .00001f && flight.cameraBlend() >= 0.f &&
                        flight.flightSpeed() >= before.flightSpeed() - .001f && speedFromTravel >= -.001f &&
                        run->enemies.front().pos.y >= before.bossY() && flight.thrust() <= 1.f &&
                        std::abs(speedFromTravel - (before.flightSpeed() + flight.flightSpeed()) * .5f) < 1.f,
                        "Early dismissal broke the camera return, boss approach or forward acceleration");
            }
            require(!run->bossIntro.active() && run->bossIntro.cameraBlend() == 0.f &&
                    run->bossIntro.flightSpeed() > reading.flightSpeed() && run->player.invulnerable >= run->phaseBreak,
                    "The return failed to carry the boost through the first overhead frame");
            const double handoff = run->bossIntro.flightDistance();
            require(music::selectedTrack(*run) == music::BossViaduct, "A skipped return dropped the Viaduct boss theme");
            const float speed = run->bossIntro.flightSpeed();
            run->update(Tick, {});
            const float nextSpeed = run->bossIntro.flightSpeed();
            require(nextSpeed >= speed && std::abs((run->bossIntro.flightDistance()-handoff)/Tick -
                    (speed+nextSpeed)*.5f) < .4f, "Flight speed or ground position jumped on the first combat tick");
        }
    }
}

void checkBossIntroduction() {
    Game opening;
    opening.startPractice(3);
    approachBoss(opening);
    opening.enemies.front().shotTimer = 1.17f;
    readBriefing(opening);
    require(opening.enemies.front().shotTimer == 1.17f && opening.enemies.front().pos.y == opening.bossIntro.bossY(),
            "Closing the channel replaced the ship already in pursuit or started its firing clock");
    Game natural = opening;
    Input held{};
    held.fire = held.focus = held.bomb = held.advance = true;
    held.moveX = 1.f;
    int frames = 0;
    for (; natural.bossIntro.active() && frames < 120; ++frames) {
        const float prior = natural.bossIntro.cameraBlend();
        natural.update(Tick, held);
        require(natural.bossIntro.cameraBlend() <= prior && prior - natural.bossIntro.cameraBlend() < .05f &&
                natural.elapsed == opening.elapsed && natural.sectorTime == opening.sectorTime &&
                natural.player.pos.x == opening.player.pos.x && natural.player.bombs == opening.player.bombs &&
                natural.shots.empty() && natural.bullets.empty() && natural.events.empty(),
                "The return tilted away from gameplay or consumed combat input before the camera settled");
    }
    require(frames * Tick >= 1.f && frames * Tick <= 1.5f &&
            !natural.bossIntro.active() && natural.bossIntro.cameraBlend() == 0.f &&
            natural.enemies.front().pos.y == 98.f && natural.phaseBreak == opening.phaseBreak,
            "Reading the last line did not lead directly into the combat-ready overhead view");
    const Enemy ready = natural.enemies.front();
    const float maxSpeed = natural.bossIntro.flightSpeed();
    const double travel = natural.bossIntro.flightDistance();
    natural.update(Tick, held);
    require(natural.player.pos.x > opening.player.pos.x && natural.player.focused &&
            countEvent(natural, EventKind::PlayerShot) == 1 && natural.player.bombs == opening.player.bombs,
            "Held flight controls or the bomb edge leaked across the return");
    for (int i = 1; i < 120; ++i) natural.update(Tick, {});
    require(maxSpeed > opening.bossIntro.flightSpeed()*2.f && natural.bossIntro.flightSpeed() == maxSpeed &&
            std::abs(natural.bossIntro.flightDistance() - travel - maxSpeed*2.f) < .01,
            "The overhead background lost its burst before the encounter established itself");
    for (int i = 0; i < 210; ++i) {
        const auto prior = natural.bossIntro;
        natural.update(Tick, {});
        require(natural.bossIntro.flightSpeed() <= prior.flightSpeed() && natural.bossIntro.flightSpeed() > 0.f &&
                natural.bossIntro.flightDistance() > prior.flightDistance(), "Combat travel stopped while settling to cruise");
    }
    require(natural.bossIntro.flightSpeed() < maxSpeed, "The chase never settled to combat cruising speed");

    Input pause{};
    pause.pause = true;
    Input skip{};
    skip.advance = true;
    for (const int offset : {4, 30, 65}) {
        Game cut = opening;
        for (int i = 0; i < offset; ++i) cut.update(Tick, {});
        const BossIntro before = cut.bossIntro;
        require(before.active(), "Skip fixture missed the active return");
        cut.update(0.f, skip);
        requireSameFlightPose(cut.bossIntro, before, "Skip jumped to a different camera pose");
        cut.update(Tick, pause);
        cut.update(.25f, {});
        require(cut.screen == Screen::Paused, "Pausing the return did not enter the pause screen");
        require(music::selectedTrack(cut) == music::BossRelay, "Pausing the camera return switched away from the boss theme");
        requireSameFlightPose(cut.bossIntro, before, "The camera moved while the return was paused");
        cut.update(Tick, pause);
        cut.setFieldWidth(480.f);
        float previous = before.cameraBlend();
        for (int i = 0; i < 34 && cut.bossIntro.active(); ++i) {
            cut.update(Tick, {});
            const float current = cut.bossIntro.cameraBlend();
            require(current <= previous + .00001f && cut.bullets.empty() && cut.events.empty(),
                    "The skipped camera moved away from gameplay or emitted combat feedback");
            previous = current;
        }
        const auto& boss = cut.enemies.front();
        require(!cut.bossIntro.active() && cut.bossIntro.cameraBlend() == 0.f &&
                boss.pos.x == 240.f && boss.pos.y == ready.pos.y &&
                boss.hp == ready.hp && boss.shotTimer == ready.shotTimer,
                "Skipping or resizing the window changed the initial encounter or delayed the return");
    }
}

void checkFinale() {
    struct Run { bool practice; StoryState story; music::Track finaleTheme; };
    for (const Run run : {Run{false, {}, music::RollCallMusic},
                          Run{false, {true, false}, music::VoicesMusic},
                          Run{false, {false, true}, music::KnocksMusic},
                          Run{false, {true, true}, music::FirstTrainMusic},
                          Run{true, {}, music::BossCathedral}}) {
        Game game;
        // Isolate the final explosion. checkFullClear reaches the same state by playing all five stages.
        game.startPractice(FinalSector);
        game.practice = run.practice;
        game.story = run.story;
        approachBoss(game);
        readBriefing(game);
        // Break every Sentinel bar directly, waiting out each transition.
        Input fire{};
        bool bossDown = false;
        for (int tick = 0; tick < 60 * 60 && !bossDown; ++tick) {
            for (Enemy& enemy : game.enemies)
                if (enemy.kind == EnemyKind::Boss && game.phaseBreak == 0.0f && enemy.pos.y > 0.0f) enemy.hp = 1;
            game.player.invulnerable = 1.0f;
            game.bullets.clear();
            game.shots.push_back({game.enemies.empty() ? Vec2{} : game.enemies.front().pos, {}});
            game.update(Tick, fire);
            for (const Event& event : game.events) bossDown |= event.kind == EventKind::BossDown;
        }
        require(bossDown && game.bossPhase == bossFor(FinalSector).phases, "The Sentinel could not be brought down");
        require(music::selectedTrack(game) == run.finaleTheme, "Final defeat selected the wrong campaign or practice music");
        require(game.screen == Screen::Playing && game.finale > BossFinale - 2 * Tick && game.enemies.empty() &&
                game.bullets.empty(), "The Sentinel did not break apart on the field before the result");
        const int score = game.player.score;
        int ruptures = 0, bursts = 0;
        Input bomb{};
        bomb.bomb = true;
        bomb.fire = true;
        bomb.moveX = 1.f;
        const int bombs = game.player.bombs;
        const float hitX=game.player.pos.x;
        float lastExitStep=0.f;
        bomb.start = true; // A held confirm must not skip the tally.
        for (int tick = 0; tick < (BossFinale + DepartureDuration + .1f) / Tick && game.screen == Screen::Playing; ++tick) {
            const float previousY=game.player.pos.y, previousDeparture=game.departure;
            game.update(Tick, bomb);
            if(previousDeparture>0.f && game.departure>0.f) {
                const float step=previousY-game.player.pos.y;
                require(step>lastExitStep && !game.player.firing, "Departing fighter did not accelerate up the field");
                lastExitStep=step;
            }
            if(tick==0) require(game.player.pos.x>hitX && !game.player.firing,
                               "Defeating the boss should keep steering while the guns fall silent");
            for (const Event& event : game.events) {
                require(event.kind!=EventKind::PlayerShot,"New player fire masked the wreck sequence");
                if (event.kind == EventKind::BossRupture)
                    require(event.value == FinalSector && ++ruptures == 1 && bursts == 0,
                            "Hull rupture was missing its district or arrived out of order");
                if (event.kind == EventKind::BossCoreBurst)
                    require(event.value == FinalSector && ruptures == 1 && ++bursts == 1,
                            "Core burst arrived out of order or repeated");
            }
            require(game.enemies.empty() && game.bullets.empty() && game.player.lives > 0, "Threats returned during the finale");
        }
        require(lastExitStep>5.f && ruptures == 1 && bursts == 1 && game.player.bombs == bombs && game.player.score == score,
                "The finale lost its chain of explosions or spent a bomb");
        if (run.practice) {
            require(game.screen == Screen::PracticeClear && !game.epilogue, "A practice flight played the campaign ending");
        } else {
            require(game.screen == Screen::SectorClear && game.player.pos.y < -50.f && game.sectorScore() == score,
                    "Final result appeared before the ship left or lost the stage score");
            for (int tick=0; tick<120; ++tick) game.update(Tick,bomb);
            require(game.screen == Screen::SectorClear && music::selectedTrack(game)==run.finaleTheme,
                    "Held confirm skipped the last result or interrupted its music");
            game.update(Tick,{});
            game.update(Tick,{.start=true});
            require(game.screen == Screen::Dialogue && game.epilogue && game.scene() == EpilogueScene &&
                    game.sector == FinalSector, "The campaign did not close with its epilogue");
            require(music::selectedTrack(game) == run.finaleTheme, "The last explosion interrupted the ending theme");
            readBriefing(game);
            require(game.recordScore() == score, "The epilogue changed the recorded score");
            start(game);
            require(!game.epilogue && game.finale == 0.0f && game.scene() == 1, "Retrying replayed the ending");
        }
    }
}

void checkControlsAndDamage() {
    Game game;
    require(game.screen == Screen::Title, "New game did not open on title");
    Input select{};
    select.start = select.advance = true;
    game.update(Tick, select);
    require(game.screen == Screen::DifficultySelect && game.difficulty == Difficulty::Normal && game.elapsed == 0.f,
            "First sortie did not offer Normal on the difficulty screen");
    game.update(Tick, select);
    require(game.screen == Screen::DifficultySelect, "Holding confirm skipped difficulty selection");
    game.update(Tick, {});
    game.update(Tick, select);
    require(game.screen == Screen::PilotSelect, "Difficulty confirmation did not open the pilot roster");
    game.update(Tick, select);
    require(game.screen == Screen::PilotSelect, "Holding confirm skipped the pilot roster");
    game.update(Tick, {});
    game.update(Tick, select);
    require(game.screen == Screen::Prologue && game.dialogueAge == 0.f, "Pilot confirmation skipped the station opening");
    game.update(Tick, select);
    require(game.screen == Screen::Prologue && game.dialogueLine == 0 && game.events.empty(),
            "Holding the pilot confirmation also confirmed the first station page");
    readPrologue(game);
    require(game.screen == Screen::Playing && game.player.lives == 3 && game.sectorTime == 0.f,
            "Launch did not enter live flight with a fresh stage clock");
    Input pause{};
    pause.pause = true;
    game.update(Tick, pause);
    game.update(Tick, {});
    require(game.screen == Screen::Paused && game.elapsed == 0.0f, "Simulation advanced while paused");
    game.update(Tick, pause);
    require(game.screen == Screen::Playing, "Pause key failed to resume");

    Input move{};
    move.moveX = move.moveY = 1.0f;
    move.focus = move.fire = true;
    const Vec2 spawn = game.player.pos;
    game.update(Tick, move);
    const float distance = std::hypot(game.player.pos.x - spawn.x, game.player.pos.y - spawn.y);
    require(std::abs(distance - 135.0f * Tick) < 0.001f, "Focused diagonal movement exceeded its speed");
    require(game.shots.size() == 2, "Primary fire did not produce a shot pair");

    // Only this unit test places stationary threats explicitly, to exercise exact collision boundaries.
    game.player.invulnerable = 0;
    game.bullets.push_back({{game.player.pos.x + 14.0f, game.player.pos.y}, {}, BulletKind::Orb, 3.0f});
    game.update(Tick, {});
    game.update(Tick, {});
    require(game.player.grazes == 1 && game.player.lives == 3, "One grazing bullet must count exactly once");
    Input bomb{};
    bomb.bomb = true;
    game.update(Tick, bomb);
    require(game.player.bombs == 2 && game.bullets.empty(), "Bomb did not consume stock and clear bullets");
    while (!game.bombsInFlight.empty()) game.update(Tick, {});
    for (int lives = 2; lives >= 0; --lives) {
        game.player.invulnerable = 0;
        game.player.bombs = 0;
        game.bullets.push_back({game.player.pos, {}, BulletKind::Orb, 3.0f});
        game.update(Tick, {});
        require(game.player.lives == lives, "Direct hit did not cost exactly one life");
        if (lives > 0) {
            game.bullets.push_back({game.player.pos, {}, BulletKind::Orb, 3.0f});
            game.update(Tick, {});
            require(game.player.lives == lives, "Respawn did not protect the player");
        }
    }
    require(game.screen == Screen::GameOver, "Final hit did not end the run");
    start(game);
    require(game.player.lives == 3 && game.player.bombs == 3 && game.player.score == 0 &&
            game.sector == 1 && game.bullets.empty(), "Retry carried state from the previous run");
}

void checkResize() {
    Game game;
    game.setFieldWidth(800.0f);
    start(game);
    require(game.fieldWidth == 800.0f && game.player.pos.x == 400.0f, "Starting a run lost the window aspect");
    game.bullets.push_back({{200.0f, 90.0f}, {60.0f, 80.0f}, BulletKind::Orb, 4.0f});
    game.shots.push_back({{300.0f, 80.0f}, {0.0f, -600.0f}});
    Enemy enemy{};
    enemy.origin = {50.0f, -40.0f}; enemy.pos = {70.0f, 65.0f}; enemy.radius = 15.0f; enemy.hp = 2;
    game.enemies.push_back(enemy);
    game.events.push_back({EventKind::Graze, {100.0f, 40.0f}});
    game.setFieldWidth(1600.0f);
    const EnemyBullet& bullet = game.bullets.front();
    require(game.player.pos.x == 800.0f && game.enemies[0].pos.x == 140.0f &&
            game.enemies[0].origin.x == 100.0f && game.shots[0].pos.x == 600.0f &&
            game.events.back().pos.x == 200.0f, "Resize displaced a live object or event from its relative lane");
    require(bullet.pos.x == 400.0f && bullet.pos.y == 90.0f && bullet.radius == 4.0f &&
            std::abs(std::hypot(bullet.velocity.x, bullet.velocity.y) - 100.0f) < 0.001f &&
            std::abs(bullet.velocity.x / bullet.velocity.y - 1.5f) < 0.001f, "Resize changed projectile speed, radius or aim");
    game.setFieldWidth(0.0f);
    require(game.fieldWidth == 1600.0f, "Minimizing the window changed the world width");
    Input right{}; right.moveX = 1.0f;
    for (int tick = 0; tick < 180; ++tick) game.update(Tick, right);
    require(game.player.pos.x == 1589.0f, "Player could not reach the new right edge");
    game.setFieldWidth(400.0f);
    require(game.player.pos.x == 389.0f, "Narrowing the playfield pushed player inside the edge margin");
}

Game collisionFixture() {
    Game game;
    start(game);
    game.player.invulnerable = 0.0f;
    return game;
}

void placeNearMiss(Game& game) {
    game.bullets.push_back({{game.player.pos.x + 14.0f, game.player.pos.y}, {}, BulletKind::Orb, 3.0f});
}

void checkPassSpeed() {
    for (const float delay : {0.f, Tick*.5f}) {
        auto game=collisionFixture();
        placeNearMiss(game);
        game.bullets.back().holdTime=delay;
        game.bullets.back().velocity.y=-360.f;
        const auto start=game.player.pos;
        game.update(Tick, {.moveY=1.f});
        const float expected=360.f+(game.player.pos.y-start.y)/Tick;
        require(expected>360.f && countEvent(game, EventKind::Graze)==1, "Missing moving graze");
        for (const auto& event:game.events) if (event.kind==EventKind::Graze)
            require(std::abs(event.passSpeed-expected)<.01f, "A delayed graze measured the unarmed part of a tick");
    }
}

void checkItemDrops() {
    Game game = collisionFixture();
    const Vec2 origin{100.f, 100.f};
    auto target = [&](EnemyKind kind) {
        Enemy enemy{};
        enemy.kind = kind;
        enemy.pos = enemy.origin = origin;
        enemy.hp = enemy.maxHp = 1;
        enemy.radius = 20.f;
        enemy.shotTimer = 5.f;
        game.enemies.push_back(enemy);
    };
    const auto dropped = [&](PickupKind kind) {
        return std::count_if(game.pickups.begin(), game.pickups.end(), [=](const Pickup& p) { return p.kind == kind; });
    };
    for (int kill = 1; kill <= 5; ++kill) {
        target(EnemyKind::Scout);
        game.shots.push_back({origin, {}});
        game.update(Tick, {});
        require(game.enemies.empty() && dropped(PickupKind::Power) == (kill < 5 ? 1 : 2) &&
                dropped(PickupKind::Score) == kill / 2, "Scout dropped the wrong type or number of items");
    }
    target(EnemyKind::Relay);
    game.player.pos.x = origin.x;
    Input bomb{};
    bomb.bomb = true;
    game.update(Tick, bomb);
    require(dropped(PickupKind::Power) == 3 && game.enemies.empty(), "A relay destroyed by a bomb lost its guaranteed core");
    for (int kill = 2; kill <= 16; ++kill) {
        target(kill % 2 == 0 ? EnemyKind::Warden : EnemyKind::Relay);
        game.shots.push_back({origin, {}});
        game.update(Tick, {});
        require(dropped(PickupKind::Power) == 2 + kill && dropped(PickupKind::Bomb) == kill / 8,
                "Armored kills should always drop a power core and supply a bomb every eighth defeat");
    }
    require(game.pickups.back().pos.x - game.pickups[game.pickups.size()-2].pos.x > 20.f,
            "An armored supply pair stacked both items on the same spot");
    const auto item = game.pickups.front();
    game.setFieldWidth(game.fieldWidth * .5f);
    require(std::abs(game.pickups.front().pos.x - item.pos.x * .5f) < .001f, "Resizing displaced a dropped core");
    Input pause{}; pause.pause = true;
    game.update(Tick, pause);
    game.update(.25f, {});
    require(game.pickups.front().age == item.age, "A paused power core kept falling");
    game.update(Tick, pause);
    game.pickups = {{{game.player.pos.x - 65.f, game.player.pos.y}, .5f}};
    game.update(Tick, {});
    require(!game.pickups.front().attracted, "A core outside the normal capture range latched early");
    Input focus{}; focus.focus = true;
    game.update(Tick, focus);
    require(game.pickups.front().attracted, "Focus failed to attract a nearby core");
    for (int i = 0; i < 40 && !game.pickups.empty(); ++i) game.update(Tick, {});
    require(game.player.power == 2 && game.pickups.empty() && countEvent(game, EventKind::PowerCollected) == 1 &&
            game.events.back().value == 2, "A homing core failed to upgrade the ship exactly once");
    game.pickups = {{game.player.pos}, {game.player.pos}, {game.player.pos}};
    const int score = game.player.score;
    game.update(Tick, {});
    require(game.player.power == MaxPower && countEvent(game, EventKind::PowerCollected) == 2 &&
            countEvent(game, EventKind::PowerMaxBonus) == 1 && game.player.score == score + MaxPowerBonus,
            "Simultaneous pickups exceeded the cap or rewarded the wrong number of bonus cores");
    game.pickups = {{{20.f, FieldHeight + 16.f}, 1.f}};
    game.update(Tick, {});
    require(game.pickups.empty() && game.player.score == score + MaxPowerBonus, "An escaped core awarded a bonus");
    game.pickups.assign(5, Pickup{.pos=game.player.pos, .kind=PickupKind::Bomb});
    game.update(Tick, {});
    require(game.player.bombs == 7 && countEvent(game, EventKind::BombCollected) == 5,
            "The initial three-slot loadout prevented the pilot from banking collected bombs");
    game.pickups = {{.pos=game.player.pos, .kind=PickupKind::Bomb}, {.pos=game.player.pos, .kind=PickupKind::Bomb},
                    {.pos=game.player.pos, .kind=PickupKind::Score}};
    game.update(Tick, {});
    require(game.pickups.empty() && game.player.bombs == 8 && countEvent(game, EventKind::BombCollected) == 1 &&
            countEvent(game, EventKind::ScoreCollected) == 2 &&
            game.player.score == score + MaxPowerBonus + FullBombBonus + ScorePickupValue,
            "A mixed collection overfilled the bomb rack or failed to credit a score token");
    for (auto kind : {PickupKind::Power, PickupKind::Bomb, PickupKind::Score})
        game.pickups.push_back({.pos=origin, .kind=kind});
    game.sectorTime = SectorDuration - Tick * .5f;
    game.update(Tick, {});
    require(game.screen == Screen::Dialogue && game.player.power == MaxPower && game.pickups.empty(),
            "Entering the boss conversation carried a loose core or lost the equipped weapon");
    game.startPractice(3);
    require(game.player.power == 1 && game.pickups.empty() && game.player.score == 0,
            "A separate drill inherited campaign power or score");
}

void checkScoreExtends() {
    Game game = collisionFixture();
    const auto collectChip = [&] {
        game.pickups.push_back({.pos=game.player.pos, .kind=PickupKind::Score});
        game.update(Tick, {});
    };
    require(game.player.lives == 3 && game.player.bombs == 3 &&
            game.scoreToNextExtend() == ExtendScoreInterval, "A new flight has the wrong reserves or extend target");
    game.player.score = ExtendScoreInterval - ScorePickupValue - 50;
    collectChip();
    require(game.player.lives == 3 && game.scoreToNextExtend() == 50 &&
            countEvent(game, EventKind::LifeExtended) == 0, "A score chip granted an early extend");
    placeNearMiss(game);
    game.update(Tick, {});
    require(game.player.lives == 4 && game.scoreToNextExtend() == ExtendScoreInterval &&
            countEvent(game, EventKind::LifeExtended) == 1, "An exact graze milestone missed its extend");
    game.update(Tick, {});
    require(countEvent(game, EventKind::LifeExtended) == 0, "A stationary score repeated its extend");

    game.player.lives = MaxLives - 1;
    game.player.score = 2 * ExtendScoreInterval - 1;
    collectChip();
    require(game.player.lives == MaxLives && countEvent(game, EventKind::LifeExtended) == 1,
            "Crossing a milestone failed to bank the eighth ship");
    game.player.score = 3 * ExtendScoreInterval - 1;
    collectChip();
    require(game.player.lives == MaxLives && countEvent(game, EventKind::LifeExtended) == 0,
            "A full hangar accepted another ship");
    --game.player.lives;
    collectChip();
    require(game.player.lives == MaxLives - 1 && countEvent(game, EventKind::LifeExtended) == 0,
            "A milestone passed at full stock was banked after a loss");
    game.player.score = 4 * ExtendScoreInterval - 1;
    collectChip();
    require(game.player.lives == MaxLives, "A later milestone failed to replace a lost ship");

    game.player.score = 5 * ExtendScoreInterval - ScorePickupValue;
    game.screen = Screen::SectorClear;
    game.update(Tick, {.start=true});
    require(game.sector == 2 && game.sectorScore() == 0 && game.scoreToNextExtend() == ScorePickupValue,
            "Entering a district reset progress toward the next extend");
    game.startPractice(2);
    require(game.player.lives == 3 && game.player.score == 0 && game.scoreToNextExtend() == ExtendScoreInterval,
            "A fresh practice run inherited score or ships");
}

void checkPowerWeapons() {
    for (int level = 1; level <= MaxPower; ++level) for (const bool focused : {false, true}) {
        Game game = collisionFixture();
        game.player.power = level;
        Input in{};
        in.fire = true;
        in.focus = focused;
        int volleys{};
        for (int tick = 0; tick < 30 && volleys < 5; ++tick) {
            game.shots.clear();
            game.update(Tick, in);
            if (!countEvent(game, EventKind::PlayerShot)) continue;
            const bool support = volleys % 4 == 0;
            const auto count = static_cast<std::size_t>(2 + (support ? level - 1 : 0));
            require(game.shots.size() == count, "Power level changed the primary rhythm or support volley size");
            if (focused)
                require(std::all_of(game.shots.begin(), game.shots.end(), [](const PlayerShot& shot) {
                    return shot.velocity.x == 0.f;
                }), "Focus did not concentrate the support guns");
            ++volleys;
        }
        require(volleys == 5, "Upgraded guns stopped firing");
    }
}

void checkPilotWeapons() {
    for (const Pilot pilot : {Pilot::Kohaku, Pilot::Shion}) {
        Game game;
        game.pilot = pilot;
        start(game);
        require(game.pilot == pilot && game.screen == Screen::Playing, "Campaign launch lost the selected pilot");
        approachBoss(game);
        Input next{};
        next.advance = true;
        game.update(Tick, next); // Reveal the captain's first line, then advance to the pilot.
        game.update(Tick, {});
        game.update(Tick, next);
        game.update(Tick, {});
        game.update(Tick, next);
        const auto reply = pilotDialogueLine(game.scene(), game.story, pilot, 1);
        require(game.dialogueLine == 1 && speakerName(reply.speaker) == pilotInfo(pilot).name &&
                game.dialogueAge == revealSeconds(reply.text), "Pilot dialogue and text reveal fell out of sync");
        for (int level = 1; level <= MaxPower; ++level) {
            for (bool focused : {false, true}) {
                game.startPractice(2);
                require(game.pilot == pilot && game.player.power == 1, "Practice launch lost the pilot or retained power");
                game.player.power = level;
                Input fire{};
                fire.fire = true;
                fire.focus = focused;
                int volleys = 0;
                for (int tick = 0; tick < 35 && volleys < 5; ++tick) {
                    game.shots.clear();
                    game.update(Tick, fire);
                    if (!countEvent(game, EventKind::PlayerShot)) continue;
                    const int support = volleys % 4 == 0 ? level - 1 : 0;
                    if (pilot == Pilot::Kohaku) {
                        require(static_cast<int>(game.shots.size()) == 3 + support &&
                                std::all_of(game.shots.begin(), game.shots.end(),
                                    [](const PlayerShot& ray) { return ray.kind == ShotKind::Fan; }),
                                "Kohaku lost a fan ray or a power level");
                        const float spread = game.shots.back().velocity.x;
                        require(std::abs(spread + game.shots.front().velocity.x) < .01f &&
                                (focused ? spread > 0.f && spread < 65.f : spread > 250.f),
                                "Kohaku's focus did not switch the fan's engagement width");
                    } else {
                        require(static_cast<int>(game.shots.size()) == 2 + support &&
                                game.shots.front().kind == ShotKind::Lance &&
                                std::all_of(game.shots.begin() + 1, game.shots.end(),
                                    [](const PlayerShot& ray) { return ray.kind == ShotKind::Seeker; }),
                                "Shion's forward lance or powered seekers were missing");
                    }
                    ++volleys;
                }
                require(volleys == 5, "Pilot stopped firing before the next support volley");
            }
        }
        game.screen = Screen::GameOver;
        start(game);
        require(game.pilot == pilot && game.practice && game.sector == 2 && game.player.power == 1,
                "Practice retry reset the pilot or retained the last flight's power");
    }
}

void checkSeekerAcquisition() {
    for (bool focused : {false, true}) {
        Game game;
        game.setFieldWidth(480.f);
        game.pilot = Pilot::Shion;
        game.startPractice(1);
        // The nearest contact is behind. The next nearest is off-axis to the right.
        // Only the more distant contact on the left sits in the focus cone.
        for (Vec2 pos : {Vec2{197.f,255.f}, Vec2{270.f,172.f}, Vec2{170.f,45.f}}) {
            Enemy scout{};
            scout.kind = EnemyKind::Scout;
            scout.pos = scout.origin = pos;
            scout.radius = 8.f;
            scout.hp = scout.maxHp = 3;
            scout.shotTimer = 5.f;
            game.enemies.push_back(scout);
        }
        game.shots.push_back({{200.f,240.f}, {0.f,-565.f}, ShotKind::Seeker});
        Input input{};
        input.focus = focused;
        game.update(Tick, input);
        require(game.shots.size() == 1, "The acquisition fixture lost its seeker before contact");
        const auto& velocity = game.shots.front().velocity;
        require((focused ? velocity.x < 0.f : velocity.x > 0.f) && std::abs(velocity.x) < 40.f && velocity.y < 0.f,
                "The seeker did not turn gradually toward an eligible forward contact");
        game.enemies.clear();
        for (int tick = 0; tick < 35; ++tick) game.update(Tick, input);
        require(game.shots.empty(), "A seeker lingered in the arena after losing its target");
    }
}

void checkPilotBossDamage() {
    for (const Pilot selected : {Pilot::Kohaku, Pilot::Shion}) {
        Game game;
        game.setFieldWidth(480.f);
        game.pilot = selected;
        game.startPractice(FinalSector);
        approachBoss(game);
        readBriefing(game);
        // Isolate the weapon and boss health gates. All damage comes from actual shots.
        constexpr int timeLimit = 60 * bossFor(FinalSector).phases;
        game.player.invulnerable = float(timeLimit);
        int phases = countEvent(game, EventKind::BossPhase);
        Input input{};
        input.fire = input.focus = true;
        for (int i = 0; i < timeLimit * 60 && game.screen == Screen::Playing; ++i) {
            if (!game.enemies.empty()) {
                const float dx = game.enemies.front().pos.x - game.player.pos.x;
                input.moveX = std::clamp(dx / (Tick * PlayerFocusSpeed), -1.f, 1.f);
            }
            game.update(Tick, input);
            phases += countEvent(game, EventKind::BossPhase);
        }
        require(phases == bossFor(FinalSector).phases && game.screen == Screen::PracticeClear && game.player.bombs == 3,
                "The pilot's weapon could not clear every boss bar from starting power");
    }
}

void checkGrazeChain() {
    Game game = collisionFixture();
    int expectedScore = 0;
    const std::array<int, 10> multipliers{1,1,2,2,2,3,3,3,3,4};
    for (int n = 0; n < 10; ++n) {
        placeNearMiss(game);
        game.update(Tick, {});
        expectedScore += 50 * multipliers[n];
        require(game.player.grazeChain == n + 1 && game.player.bestGrazeChain == n + 1 &&
                game.player.grazeMultiplier() == multipliers[n] && game.player.score == expectedScore &&
                countEvent(game, EventKind::Graze) == 1, "Graze chain awarded the wrong tier or repeated a bullet");
        const bool crossedTier = n == 2 || n == 5 || n == 9;
        require(countEvent(game, EventKind::GrazeTier) == int(crossedTier), "Graze tier cue repeated or was missed");
        if (crossedTier) require(game.events.back().value == multipliers[n], "Tier cue advertised the wrong multiplier");
    }
    Enemy scout{};
    scout.kind = EnemyKind::Scout;
    scout.pos = scout.origin = {200.0f, 100.0f};
    scout.hp = scout.maxHp = 1;
    scout.radius = 13.0f;
    game.enemies.push_back(scout);
    game.shots.push_back({scout.pos, {}});
    game.update(Tick, {});
    require(game.player.score == expectedScore + 120 && countEvent(game, EventKind::Destroy) == 1,
            "A graze multiplier changed the enemy destruction award");
    Input pause{};
    pause.pause = true;
    game.update(Tick, pause);
    const float remaining = game.player.chainTime;
    for (int i = 0; i < 20; ++i) game.update(.25f, {});
    require(game.player.chainTime == remaining && game.player.grazeChain == 10, "Pause ran down the graze timer");
    game.update(Tick, pause);
    while (game.player.chainTime > Tick * 1.1f) game.update(Tick, {});
    require(game.player.grazeChain == 10, "Chain expired early");
    game.update(Tick * 1.1f, {});
    require(game.player.grazeChain == 0 && game.player.bestGrazeChain == 10 && game.player.grazeMultiplier() == 1,
            "Chain timeout lost its run record or kept the multiplier");
    placeNearMiss(game);
    game.update(Tick, {});
    require(game.player.grazeChain == 1 && game.player.bestGrazeChain == 10, "A new chain replaced a better record");
    game.bullets.clear(); // Remove the stationary near-miss fixture before the approach ends.
    game.sectorTime = SectorDuration - .001f;
    game.update(Tick, {});
    require(game.screen == Screen::Dialogue && game.player.grazeChain == 0 && game.player.bestGrazeChain == 10,
            "Boss conversation did not reset the chain and retain its run record");
}

void checkPilotBombs() {
    auto arena = [](Pilot pilot) {
        Game g;
        g.setFieldWidth(480.f);
        g.pilot = pilot;
        g.startPractice(1);
        g.player.invulnerable = 0.f;
        return g;
    };
    auto bullet = [](Game& g, Vec2 p) {
        g.bullets.push_back({p, {}, BulletKind::Orb, 3.f});
    };
    auto target = [](Game& g, EnemyKind kind, Vec2 p, int hp) {
        Enemy e{};
        e.kind = kind;
        e.pos = e.origin = p;
        e.maxHp = e.hp = hp;
        e.radius = kind == EnemyKind::Boss ? 41.f : 13.f;
        e.shotTimer = 9.f;
        g.enemies.push_back(e);
    };
    Input trigger{};
    trigger.bomb = true;
    for (Pilot pilot : {Pilot::Nagi, Pilot::Kohaku, Pilot::Shion}) {
        auto g = arena(pilot);
        bullet(g, g.player.pos);
        g.update(Tick, {});
        require(g.player.deathbombTime > 0.f, "Pilot fixture missed its critical contact");
        g.update(0.f, trigger);
        require(g.bullets.empty() && g.player.lives == 3 && g.player.bombs == 2 &&
                g.player.deathbombTime == 0 && g.player.invulnerable >= 1.5f &&
                countEvent(g, EventKind::Deathbomb) == 1 && g.bombsInFlight.size() == 1,
                "A pilot bomb failed its point-blank, immediate last-chance rescue");
        g.update(Tick, trigger);
        require(g.player.bombs == 2, "A held bomb button spent consecutive charges");
        g.startPractice(2);
        require(g.bombsInFlight.empty() && g.bombFlash == 0.f, "Practice carried a bomb from the last district");
    }

    auto rail = arena(Pilot::Nagi);
    rail.bossPhase = 1;
    target(rail, EnemyKind::Boss, {240,98}, 145);
    bullet(rail, {274, 180}); // The bullet's own radius touches the edge of the rail.
    bullet(rail, {278, 180});
    bullet(rail, {240, 630});
    rail.update(0.f, trigger);
    require(rail.bullets.size() == 2 && rail.enemies.front().hp == 111 &&
            countEvent(rail, EventKind::BombStrike) == 1, "The rail did not cut its forward lane immediately");
    bullet(rail, {230, 300});
    rail.update(.25f, {});
    require(rail.bullets.size() == 2 && rail.enemies.front().hp == 111 &&
            countEvent(rail, EventKind::BombStrike) == 0, "Lingering rail erased off-axis threats or damaged the boss twice");

    const auto beat = [](const Game& g) {
        for (const auto& event : g.events)
            if (event.kind == EventKind::BombStrike) return audio::bombBeat(event);
        return -1;
    };
    auto fan = arena(Pilot::Kohaku);
    for (Vec2 p : {Vec2{240,90}, Vec2{53,218}, Vec2{472,430}}) bullet(fan, p);
    fan.update(.09f, trigger);
    require(fan.bullets.size() == 3 && countEvent(fan, EventKind::BombStrike) == 0,
            "A traveling charge exploded before reaching the marked area");
    fan.update(.05f, {});
    require(fan.bullets.size() == 2 && countEvent(fan, EventKind::BombStrike) == 1,
            "The center charge missed its first target or detonated the wings early");
    require(beat(fan) == 0, "A fan opened with the outer wing cue");
    auto resized = fan;
    resized.setFieldWidth(720.f);
    const auto& left = fan.bombsInFlight.front().strikes[3];
    const auto& refit = resized.bombsInFlight.front().strikes[3];
    require(std::abs(refit.to.x - left.to.x * 1.5f) < .001f && refit.to.y == left.to.y &&
            refit.trailRadius == left.trailRadius && refit.radius == left.radius,
            "Changing the field width moved the fan out of its advertised lanes");
    Input pause{}; pause.pause = true;
    fan.update(Tick, pause);
    const float held = fan.bombsInFlight.front().age;
    fan.update(.25f, {});
    require(fan.bombsInFlight.front().age == held && fan.bullets.size() == 2,
            "A delayed bomb advanced while paused");
    fan.update(Tick, pause);
    reentry_tests::finishCountdown(fan);
    fan.update(.25f, {});
    require(fan.bullets.size() == 2 && countEvent(fan, EventKind::BombStrike) == 1,
            "The inner wing charges sounded twice or reached the outer wing early");
    require(beat(fan) == 1, "The inner pair lost its separate cue");
    fan.update(.08f, {});
    require(fan.bullets.size() == 1 && fan.bullets.front().pos.x == 472 &&
            countEvent(fan, EventKind::BombStrike) == 1, "The last pair did not open both outer lanes");
    require(beat(fan) == 2, "The outer wings did not resolve the fan");

    for (int locks : {1, 2, 3}) {
        auto volley = arena(Pilot::Shion);
        volley.bossPhase = 1;
        target(volley, EnemyKind::Boss, {240,98}, 145);
        for (int i=1; i<locks; ++i) target(volley, EnemyKind::Scout, {100.f*i,340}, 5);
        volley.update(0.f, trigger);
        int heard = 0;
        for (int frame=0; frame<45; ++frame) {
            volley.update(Tick, {});
            const int sound = beat(volley);
            if (sound < 0) continue;
            require(sound == (heard + 1 == locks ? 2 : heard), "A short chain lost its final discharge");
            ++heard;
        }
        require(heard == locks, "The chain played a different number of hits than its locks");
    }

    auto chain = arena(Pilot::Shion);
    for (Vec2 p : {Vec2{90,170}, Vec2{295,325}, Vec2{215,235}})
        target(chain, EnemyKind::Scout, p, 5);
    chain.update(0.f, trigger);
    const auto& lock = chain.bombsInFlight.front();
    require(lock.count == 3 && lock.strikes[0].to.x == 295 && lock.strikes[1].to.x == 215 &&
            lock.strikes[2].from.x == 215 && lock.strikes[2].to.x == 90,
            "Chain bomb did not link distinct targets from the last contact");
    chain.update(.10f, {});
    require(chain.enemies.size() == 2 && countEvent(chain, EventKind::BombStrike) == 1,
            "Chain bomb did not reach its first contact independently");
    chain.update(.25f, {});
    require(chain.enemies.size() == 1 && countEvent(chain, EventKind::BombStrike) == 1,
            "Chain bomb did not hop to its next locked contact");
    chain.update(.10f, {});
    require(chain.enemies.empty() && countEvent(chain, EventKind::BombStrike) == 1,
            "Chain bomb failed to complete its third link");

    auto empty = arena(Pilot::Shion);
    bullet(empty, {365,550});
    bullet(empty, {410,550});
    empty.update(.1f, trigger);
    require(empty.bullets.size() == 1 && empty.bullets.front().pos.x == 410 &&
            empty.bombsInFlight.front().count == 1, "A targetless chain failed to pulse around the ship");

    for (Pilot pilot : {Pilot::Nagi, Pilot::Kohaku, Pilot::Shion}) {
        auto gated = arena(pilot);
        gated.sector = FinalSector;
        gated.bossPhase = 1;
        const auto& guardian = bossFor(FinalSector);
        target(gated, EnemyKind::Boss, {240,98}, guardian.phaseHp(1));
        gated.enemies.front().hp = 1;
        gated.update(.25f, trigger);
        require(gated.bossPhase == 2 && gated.enemies.front().hp == guardian.phaseHp(2) &&
                countEvent(gated, EventKind::BossPhase) == 1, "Bomb skipped a boss health gate");
        gated.update(.25f, {});
        require(gated.enemies.front().hp == guardian.phaseHp(2), "A delayed blast pierced the next phase's shield");
    }
}

void checkDeathbomb() {
    Input bomb{}, pause{};
    bomb.bomb = true;
    pause.pause = true;
    for (const bool hitFirst : {false, true}) {
        Game game = collisionFixture();
        const EnemyBullet hit{game.player.pos, {}, BulletKind::Diamond, 4.0f};
        if (hitFirst) game.bullets.push_back(hit);
        placeNearMiss(game);
        if (!hitFirst) game.bullets.push_back(hit);
        game.update(Tick, {});
        require(game.player.deathbombTime == DeathbombWindow && game.player.grazes == 0 &&
                game.player.score == 0 && countEvent(game, EventKind::CriticalContact) == 1 &&
                countEvent(game, EventKind::PlayerHit) == 0, "Collision priority depended on bullet order");
        game.update(Tick, pause);
        for (int i = 0; i < 6; ++i) game.update(.25f, bomb);
        require(game.player.deathbombTime == DeathbombWindow && game.player.bombs == 3,
                "Bomb input was accepted or its window expired during pause");
        game.update(Tick, pause);
        reentry_tests::finishCountdown(game);
        for (int i = 0; i < 6; ++i) game.update(Tick, {});
        require(game.player.deathbombTime > 0 && game.player.deathbombTime < Tick &&
                game.player.lives == 3 && countEvent(game, EventKind::CriticalContact) == 0,
                "A single contact retriggered or shortened the last-chance window");
        const float oldX = game.player.pos.x;
        game.setFieldWidth(game.fieldWidth * 1.5f);
        require(std::abs(game.player.pos.x - oldX * 1.5f) < .01f && game.player.deathbombTime > 0,
                "Resize cancelled a pending hit or left the craft behind");
        Game late = game;
        late.sectorTime = SectorDuration;
        Input dodge{}; dodge.moveX = -1.0f; dodge.fire = true;
        late.update(Tick, dodge);
        require(late.player.lives == 2 && late.player.deathbombTime == 0.0f &&
                late.screen == Screen::Playing && late.sector == 1 && countEvent(late, EventKind::PlayerHit) == 1,
                "An unrescued contact was escaped by moving, shooting or crossing a sector boundary");
        game.update(Tick, bomb);
        require(game.player.lives == 3 && game.player.bombs == 2 && game.bullets.empty() &&
                game.player.deathbombTime == 0 && game.player.invulnerable > 1.0f &&
                countEvent(game, EventKind::Deathbomb) == 1 && countEvent(game, EventKind::Bomb) == 0,
                "A last-chance bomb failed to save the craft with exactly one stock");
        game.update(Tick, bomb);
        require(game.player.bombs == 2 && countEvent(game, EventKind::Deathbomb) == 0,
                "Holding the rescue button consumed another stock");
    }
    Game normal = collisionFixture();
    placeNearMiss(normal);
    normal.update(Tick, {});
    normal.bullets.push_back({normal.player.pos, {}, BulletKind::Orb, 4.0f});
    normal.update(Tick, bomb);
    require(countEvent(normal, EventKind::Bomb) == 1 && countEvent(normal, EventKind::CriticalContact) == 0 &&
            countEvent(normal, EventKind::Deathbomb) == 0 && normal.player.grazeChain == 0 &&
            normal.player.bestGrazeChain == 1, "A preventive bomb was counted as a deathbomb or retained its chain");
    Game shipHit = collisionFixture();
    Enemy scout{};
    scout.kind = EnemyKind::Scout;
    scout.pos = scout.origin = shipHit.player.pos;
    scout.hp = scout.maxHp = 3;
    scout.radius = 13.0f;
    shipHit.enemies.push_back(scout);
    placeNearMiss(shipHit);
    shipHit.update(Tick, {});
    require(countEvent(shipHit, EventKind::CriticalContact) == 1 && shipHit.player.grazes == 0,
            "A ship collision allowed a simultaneous bullet graze");
    shipHit.update(.25f, {});
    require(shipHit.player.lives == 2 && countEvent(shipHit, EventKind::PlayerHit) == 1 &&
            countEvent(shipHit, EventKind::CriticalContact) == 0, "A delayed frame double-charged the same contact");
}

void checkMidbossExit() {
    for(int sector=1;sector<=ExtraSector;++sector) for(float hz:{30.f,60.f,120.f}) {
        const float dt=1.f/hz;
        Enemy e{};
        e.kind=EnemyKind::Midboss;
        e.pos={240.f,85.f};
        e.retreat=true;
        float oldY=e.pos.y;
        float turn=0.f;
        while(oldY>=-64.f) {
            const auto from=e.pos;
            const float mid=e.leaving+.5f*dt;
            MidbossExit::advance(e,sector,dt);
            oldY-=(185.f+440.f*e.leaving)*dt;
            const float angle=MidbossExit::heading(mid,sector);
            const float dx=e.pos.x-from.x,dy=e.pos.y-from.y;
            const float alignment=(-std::sin(angle)*dx+std::cos(angle)*dy)/std::hypot(dx,dy);
            require(alignment>.993f && std::abs(angle)>=turn-.001f,
                    "A yielding interceptor slid backwards or reversed its turn");
            turn=std::abs(angle);
            require((e.pos.x-240.f)*(sector%2 ? 1.f : -1.f)>=0.f && e.pos.y<104.f,
                    "Interceptor left its departure lane");
            require((e.pos.y>=-64.f)==(oldY>=-64.f),"The exit changed the departure tick");
        }
        require(turn>3.14f && std::abs(e.pos.y-oldY)<.001f,
                "A yielding pilot did not settle on the original exit");
    }
}

void checkBarrageLight() {
    BarrageLight light;
    std::array<EnemyBullet,70> rounds{};
    for(auto& b:rounds) {
        b.pos={24.f,57.f};
        b.velocity={0.f,154.f};
        b.flight=.12f;
        b.radius=4.f;
    }
    rounds[0].holdTime=.3f;
    rounds[0].flight=.009f;
    rounds[1].fieldRound=true;
    rounds[1].flight=.03f;
    rounds[2].pos.x=425.f;
    rounds[2].flight=.04f;
    rounds[3].crossfireRound=true;
    rounds[3].flight=.02f;
    rounds[4].flight=.01f;
    rounds[4].pos.y=1.f;
    EnemyBullet edge=rounds[2];
    edge.pos={480.f,FieldHeight};
    require(!BarrageLight::onGlass(rounds[0],480.f) && BarrageLight::onGlass(edge,480.f) &&
            !BarrageLight::onGlass(edge,479.f),"A socket lit up as a shell or a live edge went dark");
    edge.pos.y=-1.f;
    require(!BarrageLight::onGlass(edge,480.f),"An offscreen round joined a cancellation");
    const auto lamps=light.emitters(rounds,480.f,.06f);
    require(lamps[0]==&rounds[5] && lamps[1]==&rounds[2],
            "A waiting, offscreen or secondary muzzle stole the reflected light");
    const auto hot=light.exposure;
    require(hot[0]>.2f && hot[0]<.6f && hot[1]<.03f && hot[2]==0.f && hot[3]==0.f,
            "An upper salvo closed the whole street or flashed on in a single frame");
    light.emitters({},480.f,0.f);
    require(light.exposure==hot,"Pausing advanced the wet street lighting");
    light.emitters({},480.f,.06f);
    require(light.exposure[0]<hot[0] && light.exposure[0]>.80f*hot[0],
            "Clearing a salvo bleached the street");
    light={};
    for(auto& b:rounds) { b.pos={240.f,320.f}; b.holdTime=0.f; }
    light.emitters(rounds,480.f,.06f);
    for(auto v:light.exposure) require(v>0.f && v==light.exposure[0],"Exposure jumped at a quadrant seam");
}

void checkCounterPorts() {
    int checked=0,hidden=0,delayed=0,coast=0;
    for(int sector=1;sector<=ExtraSector;++sector) for(bool mid:{false,true})
    for(float width:{320.f,480.f,720.f}) for(const Vec2 from:std::array<Vec2,5>{{
        {240.f,519.f},{13.f,15.f},{90.f,62.f},{473.f,621.f},{348.f,301.f}
    }}) for(int bearing=0;bearing<12;++bearing) {
        SignaturePlan p;
        p.kind=encounterTechnique(sector,1,0,mid); p.phase=1;
        p.width=480.f; p.height=FieldHeight; p.difficulty=Difficulty::Ultimate;
        p.side=bearing%2 ? 1 : -1;
        const float angle=bearing*3.14159265f/6.f;
        const Vec2 to{from.x+60.f*std::cos(angle),from.y+60.f*std::sin(angle)};
        SignatureCounter bank;
        bank.arm(p,sector,1,from,to,bearing%3==0 ? .35f : 1.1f);
        bank.refit(width/p.width);
        for(int i=0;i<bank.count();++i) {
            const auto path=bank.path(i);
            const auto port=counterPort(path,width,p.height);
            const float hit=path.hold+port.travel;
            const float speed=std::hypot(port.direction.x,port.direction.y);
            require(port.travel>0.f && std::isfinite(port.travel) &&
                    SignatureCounter::distance(port.at,path.pointAt(hit))<.015f,
                    "An oblique launcher left the path of the live round");
            for(float back:{0.f,4.f,GunPort::Sleeve}) {
                const Vec2 v{port.at.x-back*port.direction.x/speed,port.at.y-back*port.direction.y/speed};
                require(v.x>=-.02f && v.x<=width+.02f && v.y>=-.02f && v.y<=p.height+.02f &&
                        (v.y>=43.98f || std::abs(v.x-width*.5f)>=gaugeHalfWidth(width)-.02f),
                        "The gauge or bezel clipped a loaded counter sleeve");
            }
            const float snap=hit+.08f;
            EnemyBullet b;
            b.pos=path.pointAt(snap); b.velocity=path.velocityAt(snap); b.acceleration=path.acceleration;
            b.flight=snap-path.hold; b.curveTime=std::max(0.f,path.curveTime-b.flight);
            b.coast=std::max(0.f,b.flight-path.curveTime);
            const auto echoed=counterPort(b.launchPath(),width,p.height);
            require(SignatureCounter::distance(port.at,echoed.at)<.10f &&
                    std::abs(port.travel-echoed.travel)<.0002f,
                    "A moving counter sleeve jumped after its round went live");
            ++checked;
            if(path.origin.y<0.f && port.at.y>44.f) ++hidden;
            if(path.hold>.08f) ++delayed;
            if(b.coast>0.f) ++coast;
        }
    }
    require(checked>10000 && delayed>100 && hidden>100 && coast>0,
            "The counter sweep missed a bearing, gauge, late hammer or coast");
}

void checkStreamPorts() {
    int checked=0,late=0;
    for(int sector=1;sector<=ExtraSector;++sector) for(bool mid:{false,true})
    for(float width:{320.f,480.f,720.f}) for(int hand:{-1,1}) for(bool reply:{false,true}) {
        SignaturePlan p;
        p.kind=encounterTechnique(sector,1,0,mid);
        p.side=hand; p.phase=1; p.width=width; p.height=FieldHeight;
        p.beats=p.authoredBeats(); p.focus={width*.49f,491.f};
        SignatureAperture bank;
        bank.arm(p,sector,0,1.f,reply);
        for(int edge=0;edge<4;++edge) for(int j=0;j<bank.edgeCount(edge);++j) {
            const auto path=bank.path(edge,j);
            const auto port=streamPort(path,width,p.height);
            const float hit=path.hold+port.travel;
            const auto head=path.pointAt(hit);
            require(port.travel>0.f && port.travel<GunPort::Search &&
                    std::hypot(head.x-port.at.x,head.y-port.at.y)<.01f,
                    "A visible sleeve left its actual shot path");
            const float inset=bank.alongHeight ? std::min(head.y,p.height-head.y) :
                                                 std::min(head.x,width-head.x);
            require(inset>=GunPort::Sleeve-.01f,"Exposure hid a loaded barrel under the bezel");
            for(float time:{0.f,path.hold+.025f,hit,hit+.08f}) {
                EnemyBullet b;
                b.pos=path.pointAt(time); b.velocity=path.velocityAt(time);
                b.flight=std::max(0.f,time-path.hold); b.holdTime=std::max(0.f,path.hold-time);
                b.curveTime=std::max(0.f,path.curveTime-b.flight);
                b.coast=std::max(0.f,b.flight-path.curveTime);
                b.acceleration=path.acceleration;
                const auto echoed=streamPort(b.launchPath(),width,p.height);
                require(std::hypot(echoed.at.x-port.at.x,echoed.at.y-port.at.y)<.16f &&
                        std::abs((b.flight-b.holdTime-echoed.travel)-(time-hit))<.0002f,
                        "A delayed gun jumped or flashed on the wrong beat after hand-off");
            }
            ++checked;
            if(path.hold>.18f) ++late;
        }
    }
    require(checked>1000 && late>100,"The port sweep missed the long delays");
}

void checkProjectileWake() {
    // Include a partial tick at both the muzzle and the end of the bend.
    for(float turn:{0.f,5.7f,-8.1f}) for(int rate:{30,60,120}) {
        const BarragePath path{.origin={130.f,84.f},.velocity={49.f,252.f},
            .acceleration={-120.f,64.f},.curveTime=.083f,.turnRate=turn,.hold=.054f,.turnAspect=1.32f};
        auto g=collisionFixture();
        EnemyBullet bullet{path.origin,path.velocity,BulletKind::Orb,4.f};
        bullet.acceleration=path.acceleration;
        bullet.turnRate=turn;
        bullet.turnAspect=path.turnAspect;
        bullet.curveTime=path.curveTime;
        bullet.holdTime=path.hold;
        g.bullets={bullet};
        for(int i=1;i<=rate/4;++i) {
            g.update(1.f/rate,{});
            require(g.bullets.size()==1,"Probe lost the projectile before the straight exit");
            const auto& b=g.bullets.front();
            const auto start=b.launchPath();
            require(std::hypot(start.velocity.x-path.velocity.x,start.velocity.y-path.velocity.y)<.003f &&
                    std::abs(start.curveTime-path.curveTime)<.0001f,"Lost launch tangent while rewinding a bend");
            for(float lag:{0.f,.029f,.097f,.5f}) {
                const auto at=b.pastPosition(lag), expected=path.pointAt(float(i)/rate-lag);
                require(std::hypot(at.x-expected.x,at.y-expected.y)<.002f,
                        "Round wake crossed its muzzle, cut a corner or moved before release");
            }
        }
    }
}

void checkInterceptorWake() {
    for(auto pilot:{Pilot::Nagi,Pilot::Kohaku,Pilot::Shion}) {
        const auto deck=interceptorProfile(pilot);
        for(float bank:{-.31f,0.f,.31f}) for(int side:{-1,1}) {
            const InterceptorWake::Sample pose{{140.f,467.f},bank,2.f};
            const auto jet=InterceptorWake::point(pose,side,0.f,pilot);
            const float x=jet.x-pose.centre.x,y=jet.y-pose.centre.y;
            const float spread=x*std::cos(bank)+y*std::sin(bank);
            const float aft=y*std::cos(bank)-x*std::sin(bank);
            require(std::abs(spread-side*deck.spacing*deck.squeeze(bank))<.001f &&
                    std::abs(aft-deck.aft)<.001f,"A banking wing left the exhaust floating beside its nozzle");
        }
    }
    InterceptorWake wake;
    wake.follow({160,450},0.f,0.f,true);
    wake.follow({192,450},.3f,.08f,false);
    wake.follow({160,450},-.3f,.16f,false);
    require(wake.count>=9 && wake.count<=int(wake.samples.size()),"A slow frame truncated the exhaust trail");
    const auto& turn=wake.samples[4];
    const auto a=InterceptorWake::point(turn,-1,.16f-turn.time);
    const auto b=InterceptorWake::point(turn,1,.16f-turn.time);
    require(a.x>166.f && b.x>a.x && a.y>464.f && b.y>a.y,"Reversing across the lane dragged both past nozzles sideways");
    const int count=wake.count;
    wake.follow({160,450},-.3f,.16f,false);
    require(wake.count==count,"A paused frame advanced the wake");
    wake.follow({240,550},0.f,.17f,true);
    require(wake.count==1 && wake.samples[0].centre.x==240.f,"Respawn left a trail to the last hit");
    wake.follow({410,550},0.f,.48f,false);
    require(wake.count==1 && wake.samples[0].centre.x==410.f,"Suspending the window drew a line across the field");
}

void checkSweptShots() {
    const auto scout=[](float y) {
        Enemy e;
        e.kind=EnemyKind::Scout;
        e.pos=e.origin={240.f,y};
        e.radius=13.f;
        e.shotTimer=30.f;
        e.hp=e.maxHp=3;
        return e;
    };
    // Both ends of the lance's first step lie outside the moving scout.
    // At 60 Hz it crosses the rim. At 120 Hz we must get the same hit.
    for(int steps:{1,2}) for(int side:{-1,1}) for(float offset:{15.f,16.5f}) {
        Game g=collisionFixture();
        g.setFieldWidth(480.f);
        g.enemies={scout(145.f)};
        g.shots.push_back({{240.f+side*offset,153.f},{0.f,-840.f}});
        int hits=0;
        for(int i=0;i<steps;++i) {
            g.update(Tick/steps,{});
            for(const auto& e:g.events) if(e.kind==EventKind::ShotImpact) {
                ++hits;
                const float y=145.f+118.f*(153.f-e.pos.y)/840.f;
                require(std::abs(std::hypot(e.pos.x-240.f,e.pos.y-y)-16.f)<.002f &&
                        std::cos(e.impactAngle)*side>.93f && std::sin(e.impactAngle)>0.f,
                        "Moving rim contact or normal was sampled after the impact");
            }
        }
        const bool hit=offset<16.f;
        require(g.shots.empty()==hit && g.enemies.front().hp==3-int(hit) && hits==int(hit),
                "A glancing hit or a clean miss depended on the frame boundaries");
    }
    for(bool reverse:{false,true}) {
        Game g=collisionFixture();
        g.setFieldWidth(480.f);
        g.enemies={scout(130.f),scout(143.f)};
        if(reverse) std::reverse(g.enemies.begin(),g.enemies.end());
        g.shots.push_back({{240.f,160.5f},{0.f,-840.f}});
        g.update(Tick,{});
        require(g.shots.empty() && countEvent(g,EventKind::ShotImpact)==1 &&
                g.enemies[reverse?0:1].hp==2 && g.enemies[reverse?1:0].hp==3,
                "A lance ignored the nearer hull when formation order changed");
    }
    Game edge=collisionFixture();
    edge.setFieldWidth(480.f);
    edge.enemies={scout(0.f)};
    edge.shots.push_back({{255.f,8.f},{0.f,-840.f}});
    edge.update(Tick*2.f,{});
    require(edge.enemies.front().hp==2 && edge.shots.empty(),
            "An exiting shot was culled before hitting the edge of the arena");
}

void checkSweptDrone() {
    // Follow the first real Spire launch until the wing is clear of the
    // mother ship. Offset a normal lance to either side of the relative path.
    Game g;
    g.difficulty=Difficulty::Ultimate;
    g.practice=true;
    g.pilot=Pilot::Shion;
    g.practiceSector=3;
    g.practicePlan={PracticeStart::Guardian,1};
    g.screen=Screen::PilotSelect;
    g.update(Tick,{.start=true});
    for(int i=0;i<360;++i) {
        if(g.enemies.empty() || g.enemies.front().funnels.empty()) {
            g.update(Tick,{});
            continue;
        }
        const Game before=g;
        g.update(Tick,{});
        if(g.enemies.empty() || g.enemies.front().funnels.empty()) continue;
        const auto& a=before.enemies.front().funnels.front();
        const auto& b=g.enemies.front().funnels.front();
        const auto p=a.bodyCentre(), q=b.bodyCentre(), hull=g.enemies.front().pos;
        if(a.mode!=FunnelMode::Launching || std::abs(p.x-q.x)<1.75f ||
           std::hypot(p.x-hull.x,p.y-hull.y)<88.f) continue;
        const float dx=q.x-p.x,dy=q.y-p.y+840.f*Tick;
        const float length=std::hypot(dx,dy);
        constexpr float r=RelayFunnel::Radius+5.f;
        for(float gap:{r-.5f,r+.5f}) for(int side:{-1,1}) {
            Game test=before;
            const Vec2 start{p.x+.5f*dx+side*gap*dy/length,p.y+.5f*dy-side*gap*dx/length};
            test.shots.push_back({start,{0.f,-840.f}});
            test.update(Tick,{});
            const bool hit=gap<r;
            require(test.enemies.front().funnels.front().hp==a.hp-int(hit) &&
                    test.shots.empty()==hit && countEvent(test,EventKind::ShotImpact)==int(hit),
                    "A moving drone absorbed a miss or let a glancing shot through");
            if(!hit) continue;
            const float t=.5f-std::sqrt(r*r-gap*gap)/length;
            for(auto& e:test.events) if(e.kind==EventKind::ShotImpact) {
                const float x=std::lerp(p.x,q.x,t),y=std::lerp(p.y,q.y,t);
                require(e.impactTarget==EnemyKind::Relay && std::abs(e.pos.x-start.x)<.002f &&
                        std::abs(e.pos.y-(start.y-840.f*Tick*t))<.002f &&
                        std::abs(x+r*std::cos(e.impactAngle)-e.pos.x)<.002f &&
                        std::abs(y+r*std::sin(e.impactAngle)-e.pos.y)<.002f,
                        "Drone feedback was detached from the actual moving rim");
            }
            // Destroy the same wing at this instant. The falling halves keep
            // its own velocity and the award belongs to just one bar.
            Game lethal=before;
            lethal.enemies.front().funnels.front().hp=1;
            const bool alreadyAwarded=side<0;
            if(alreadyAwarded) lethal.phaseSeal.interception=200;
            lethal.shots.push_back({start,{0.f,-840.f}});
            lethal.update(Tick,{});
            const auto loss=std::find_if(lethal.events.begin(),lethal.events.end(),[](const auto& e){
                return e.kind==EventKind::Destroy && e.droneBreak;
            });
            require(loss!=lethal.events.end() && !loss->hullBreak && !loss->droneBreak->midboss &&
                    loss->value==(alreadyAwarded?0:400) && lethal.player.score==before.player.score+loss->value &&
                    lethal.phaseSeal.interception==(alreadyAwarded?200:400),
                    "An intercept replayed the bar's award or dropped the wing identity");
            const auto v=loss->droneBreak->velocity;
            require(std::abs(loss->pos.x-std::lerp(p.x,q.x,t))<.002f &&
                    std::abs(loss->pos.y-std::lerp(p.y,q.y,t))<.002f &&
                    std::abs(v.x*Tick-(q.x-p.x))<.002f && std::abs(v.y*Tick-(q.y-p.y))<.002f &&
                    loss->droneBreak->span==droneSpan(31.f),
                    "A destroyed wing snapped to its final position or lost its momentum");
        }
        return;
    }
    throw std::runtime_error("No Spire sortie reached the moving shot fixture");
}

void checkShotImpact() {
    for (const auto kind : {EnemyKind::Scout, EnemyKind::Lancer, EnemyKind::Relay, EnemyKind::Warden,
                            EnemyKind::Midboss, EnemyKind::Boss}) {
        Game contact = collisionFixture();
        if (kind == EnemyKind::Boss) contact.bossPhase = 1;
        Enemy target{};
        target.kind = kind;
        target.pos = target.origin = {contact.fieldWidth * .5f, 98.f};
        target.hp = target.maxHp = 32;
        target.radius = 20.f;
        target.shotTimer = 3.f;
        contact.enemies.push_back(target);
        contact.shots.push_back({target.pos, {}});
        contact.update(Tick, {});
        const auto impact = std::find_if(contact.events.begin(), contact.events.end(),
            [](const Event& e) { return e.kind == EventKind::ShotImpact; });
        require(impact != contact.events.end() && impact->impactTarget == kind && contact.enemies.front().hp == 31,
                "Hit feedback lost the struck hull or its damage");
    }

    Game game = collisionFixture();
    for (float x : {180.f, 280.f}) {
        Enemy target{};
        target.kind = EnemyKind::Lancer;
        target.pos = target.origin = {x, 100.f};
        target.hp = target.maxHp = 5;
        target.radius = 17.f;
        target.shotTimer = 3.f;
        game.enemies.push_back(target);
        for (int n = 0; n < 2; ++n) game.shots.push_back({{x, 128.f}, {0.f,-840.f}});
    }
    game.update(2.0f * Tick, {});
    require(countEvent(game, EventKind::ShotImpact) == 2, "Shot feedback must occur only once per struck enemy per update");
    for (const auto& e : game.events) if (e.kind == EventKind::ShotImpact) {
        require((e.pos.x == 180.f || e.pos.x == 280.f) && e.pos.y > 119.f && e.pos.y < 126.f,
                "Shot impact did not land on the incoming shot path at the target surface");
        require(std::sin(e.impactAngle)>.85f,"Formation impact did not follow the surface of the hull");
    }
    for (const auto& e : game.enemies) {
        require(e.hp == 3, "Suppressing duplicate hit feedback suppressed real damage");
        game.shots.push_back({e.pos, {}});
    }
    game.update(Tick, {});
    require(countEvent(game, EventKind::ShotImpact) == 2, "The next update lost valid hit feedback");
    for (auto& e : game.enemies) {
        e.hp = 1;
        game.shots.push_back({e.pos, {}});
    }
    game.update(Tick, {});
    require(countEvent(game, EventKind::Destroy) == 2 && countEvent(game, EventKind::ShotImpact) == 0,
            "Lethal shots also emitted ordinary armor impact feedback");
    for(const auto& event:game.events) if(event.kind==EventKind::Destroy) {
        require(event.impactTarget==EnemyKind::Lancer && event.hullBreak &&
                event.hullBreak->age>0.f && std::abs(event.hullBreak->velocity.x)>1.f &&
                event.hullBreak->velocity.y==0.f, // These lancers have just levelled off at y=105.
                "A destroyed formation hull lost its type or last flight velocity");
    }

    Game shielded = collisionFixture();
    shielded.sector = FinalSector;
    shielded.bossPhase = 1;
    shielded.phaseBreak = .5f;
    Enemy boss{};
    boss.kind = EnemyKind::Boss;
    boss.origin = boss.pos = {shielded.fieldWidth * .5f, 98.f};
    boss.maxHp = bossFor(FinalSector).phaseHp(1);
    boss.hp = 1;
    boss.radius = 41.f;
    shielded.enemies.push_back(boss);
    shielded.update(Tick, {});
    require(countEvent(shielded, EventKind::ShieldDeflect) == 0, "The shield sounded without an incoming shot");
    shielded.shots.push_back({boss.pos, {}});
    shielded.shots.push_back({boss.pos, {}});
    shielded.update(Tick, {});
    const auto deflect = std::find_if(shielded.events.begin(), shielded.events.end(),
        [](const Event& e) { return e.kind == EventKind::ShieldDeflect; });
    require(shielded.enemies.front().hp == 1 && shielded.shots.empty() &&
            countEvent(shielded, EventKind::ShotImpact) == 0 && countEvent(shielded, EventKind::ShieldDeflect) == 1 &&
            deflect->impactTarget == EnemyKind::Boss, "Shield contacts damaged the boss or duplicated feedback");
    for(int side:{-1,1}) {
        const auto center=shielded.enemies.front().pos;
        shielded.shots.push_back({{center.x+side*54.f,center.y},{-side*1080.f,0.f}});
        shielded.update(Tick,{});
        const auto bounce=std::find_if(shielded.events.begin(),shielded.events.end(),
            [](const Event& e){return e.kind==EventKind::ShieldDeflect;});
        require(bounce!=shielded.events.end(),"Missing shield contact");
        const auto end=shielded.enemies.front().pos;
        const float t=(54.f-(bounce->pos.x-center.x)*side)/(1080.f*Tick);
        require(t>=0.f && t<=1.f && std::cos(bounce->impactAngle)*side>.96f &&
                std::abs(std::hypot(bounce->pos.x-std::lerp(center.x,end.x,t),
                                    bounce->pos.y-std::lerp(center.y,end.y,t))-44.f)<.02f,
                "Shield reflection lost the incoming side of a moving guardian");
    }
    shielded.phaseBreak = 0.0f;
    placeNearMiss(shielded);
    shielded.update(Tick, {});
    shielded.shots.push_back({boss.pos, {}});
    shielded.shots.push_back({boss.pos, {}});
    shielded.update(Tick, {});
    require(shielded.bossPhase == 2 && countEvent(shielded, EventKind::BossPhase) == 1 &&
            countEvent(shielded, EventKind::ShotImpact) == 0 && countEvent(shielded, EventKind::ShieldDeflect) == 0 &&
            shielded.player.grazeChain == 0 &&
            shielded.player.bestGrazeChain == 1, "Phase break duplicated impact feedback or carried an active chain");
}

void checkOpeningPace() {
    Game game;
    start(game);
    float firstContact = 0.0f, firstVolley = 0.0f;
    int arrivals = 0, openingFormation = 0, volleys = 0;
    for (int tick = 0; tick < static_cast<int>((RadioWindow + 10.0f) / Tick); ++tick) {
        game.update(Tick, {});
        if (!openingFormation && !game.enemies.empty()) {
            openingFormation = static_cast<int>(game.enemies.size());
            require(std::all_of(game.enemies.begin(), game.enemies.end(), [](const Enemy& e) {
                return e.kind == EnemyKind::Scout;
            }), "The introductory wave stopped teaching scout fire in isolation");
        }
        for (const Enemy& e : game.enemies) {
            if (e.age <= Tick) ++arrivals;
            if (!firstContact && e.pos.y >= 0.0f) firstContact = game.elapsed;
        }
        for (const Event& e : game.events) {
            if (e.kind == EventKind::EnemyShot) {
                ++volleys;
                if (!firstVolley) firstVolley = game.elapsed;
            }
        }
    }
    require(firstContact >= RadioWindow && firstContact < RadioWindow + 0.5f, "Opening formation missed the end of the radio window");
    require(firstVolley > firstContact + 0.4f && firstVolley < RadioWindow + 2.0f, "Opening volley did not have its windup");
    require(openingFormation == 3, "The introductory wave did not start with three scouts");
    require(arrivals >= 8 && volleys >= 9, "Opening formations left too much empty time");

    Game moving;
    start(moving);
    const Vec2 spawn = moving.player.pos;
    Input launch{};
    launch.moveX = 1.0f;
    launch.fire = true;
    int shotPairs = 0;
    for (int tick = 0; tick < 30; ++tick) {
        moving.update(Tick, launch);
        for (const Event& event : moving.events) shotPairs += event.kind == EventKind::PlayerShot;
    }
    require(std::abs(moving.player.pos.x - spawn.x - 210.0f) < 0.01f, "Normal movement lost its new response");
    require(shotPairs >= 6, "Primary fire did not sustain its faster cadence");
}

void checkEnemyAttackCues() {
    struct VolleyCase { EnemyKind source; int sector, volley; EnemyAttack cue; };
    constexpr VolleyCase cases[]{
        {EnemyKind::Scout, 1, 0, EnemyAttack::Needle},
        {EnemyKind::Lancer, 2, 0, EnemyAttack::Fan},
        {EnemyKind::Relay, 3, 0, EnemyAttack::Ring},
        {EnemyKind::Relay, 4, 0, EnemyAttack::Curtain},
        {EnemyKind::Relay, 4, 1, EnemyAttack::Fan},
        {EnemyKind::Boss, 1, 0, EnemyAttack::BossSalvo},
        {EnemyKind::Boss, 2, 0, EnemyAttack::BossSalvo},
        {EnemyKind::Boss, 3, 0, EnemyAttack::BossSpiral},
        {EnemyKind::Boss, 4, 0, EnemyAttack::Curtain},
        {EnemyKind::Boss, 5, 0, EnemyAttack::BossSpiral},
    };
    for (const auto& [source, sector, volley, cue] : cases) {
        Game game = collisionFixture();
        game.sector = sector;
        game.bossPhase = source == EnemyKind::Boss ? std::min(2,bossFor(sector).phases) : 0;
        auto& enemy = game.enemies.emplace_back();
        enemy.kind = source;
        enemy.pos = enemy.origin = {game.fieldWidth * .5f, 98.f};
        enemy.hp = enemy.maxHp = 10;
        enemy.volley = volley;
        enemy.shotTimer = Tick * 1.5f;

        game.update(Tick, {});
        require(game.enemies.front().tell.pattern != AttackPattern::None && game.bullets.empty() &&
                countEvent(game, EventKind::EnemyShot) == 0, "Enemy weapon sounded during its windup");
        const auto warning = game.enemies.front().tell;
        require(game.bossDischarge.attack.pattern == AttackPattern::None, "Windup recoiled before the shot");
        if (source == EnemyKind::Scout || (source == EnemyKind::Boss && warning.pattern != AttackPattern::Curtain)) {
            Game close = game;
            const auto position = close.enemies.front().pos;
            close.player.pos = {position.x + 45.f, position.y};
            close.update(Tick, {});
            require(close.enemies.front().volley == volley + 1 && close.bullets.empty() &&
                    countEvent(close, EventKind::EnemyShot) == 0 && close.bossDischarge.attack.pattern == AttackPattern::None,
                    "Cancelled close-range volley produced a discharge");
        }
        game.update(Tick, {});
        const auto fired = std::find_if(game.events.begin(), game.events.end(), [](const Event& event) {
            return event.kind == EventKind::EnemyShot;
        });
        require(game.bullets.size() > 1 && countEvent(game, EventKind::EnemyShot) == 1 &&
                fired->enemyAttack == cue && fired->value == (source == EnemyKind::Boss ? sector : 0),
                "Enemy volley must sound exactly once with its own attack cue and source");
        if (source == EnemyKind::Boss) {
            const auto& release = game.bossDischarge;
            require(release.firedAt == game.elapsed && release.attack.pattern == warning.pattern &&
                    release.attack.angle == warning.angle && release.attack.echo.angle == warning.echo.angle &&
                    release.attack.gateX == warning.gateX && release.attack.curtainRows == warning.curtainRows,
                    "Recoil did not carry the two firing banks or curtain that actually launched");
        }
        game.update(Tick, {});
        require(countEvent(game, EventKind::EnemyShot) == 0, "Volley sounded again while its bullets were in flight");
    }
}

void checkBossTell(Game game) {
    while (game.bossIntro.active()) game.update(.25f, {});
    const int phase = game.bossPhase;
    const float escapeDirection = game.player.pos.x < game.fieldWidth * 0.5f ? 1.0f : -1.0f;
    AttackTell locked{};
    float previous = 0.0f;
    int warningTicks = 0, curtainCues = 0;
    for (int tick = 0; tick < 5 * 60 && game.bullets.empty(); ++tick) {
        Input input{};
        input.moveX = warningTicks ? escapeDirection : 0.0f;
        game.update(Tick, input);
        const auto& tell = game.enemies.front().tell;
        for (const auto& event : game.events) if (event.kind == EventKind::CurtainWarning) {
            ++curtainCues;
            require(warningTicks == 0 && tell.pattern == AttackPattern::Curtain &&
                    event.pos.x == tell.gateX && event.pos.y == 0.0f, "Curtain cue missed the first locked gate frame");
        }
        if (tell.pattern == AttackPattern::None) continue;
        if (warningTicks == 0) locked = tell;
        if(previous<tell.press.aimLock()) locked.press=tell.press;
        ++warningTicks;
        require(tell.angle == locked.angle && tell.echo.angle == locked.echo.angle && tell.gateX == locked.gateX,
                "Enemy retargeted while displaying its warning");
        require(tell.progress >= previous && tell.progress < 1.0f, "Attack warning did not advance monotonically");
        require(game.bullets.empty(), "Live projectile appeared while its attack was still winding up");
        previous = tell.progress;
    }
    require(warningTicks >= 23 && !game.bullets.empty(), "Boss fired without a readable warning or never fired");
    const bool engraved=CathedralPress::uses(game.sector,phase);
    const bool curtain = game.sector == 4 || (game.sector == FinalSector && phase >= 3 && !engraved);
    const bool ring = game.sector == 3 || (game.sector == FinalSector && phase == 2);
    const auto pattern = curtain ? AttackPattern::Curtain : ring ? AttackPattern::Ring : AttackPattern::Fan;
    require(locked.pattern == pattern && curtainCues == int(curtain),
            "Boss did not telegraph its district's opening volley or announced a different attack");
    require(game.enemies.front().tell.pattern == AttackPattern::None, "Warning outlived its volley");
    if (curtain) {
        require(locked.curtainRows == (game.sector == 4 ? std::min(phase,3) : 2), "Boss gate advertised the wrong number of rows");
        std::size_t shot = 0;
        for (int row = 0; row < locked.curtainRows; ++row) {
            for (float x = 8.0f + row * 10.0f; x < game.fieldWidth; x += 20.0f) {
                if (std::abs(x - locked.gateX) < locked.gateHalfWidth) continue;
                require(shot < game.bullets.size() && game.bullets[shot].pos.x == x, "Curtain disagreed with the advertised opening");
                ++shot;
            }
        }
        require(shot == game.bullets.size(), "Unexpected projectile inside the safe opening");
    } else {
        const bool layered = ((game.sector == 2 || game.sector == 3) && phase >= 2) || game.sector == FinalSector;
        require((locked.echo.count > 0) == layered && bool(locked.press.bar)==engraved,
                "Volley layers or shape disagreed with its warning");
        size_t shot = 0;
        for (bool echo : {false,true}) {
            const auto rays=echo ? locked.echo : locked.primary();
            for (int i = 0; i < rays.count; ++i) {
                const auto path=locked.rayPath(game.enemies.front().pos,echo,i);
                const auto position=path.pointAt(Tick), velocity=path.velocityAt(Tick);
                // Type wholly beyond the paper and travelling away leaves immediately.
                if(engraved && !path.extinguishAtBend &&
                   ((position.x < -20 && velocity.x<=0) || (position.x>game.fieldWidth+20 && velocity.x>=0) ||
                    (position.y < -20 && velocity.y<=0) || (position.y>FieldHeight+20 && velocity.y>=0))) continue;
                require(shot<game.bullets.size(),"A telegraphed projectile was missing at launch");
                const auto& bullet = game.bullets[shot++];
                require(bullet.kind==path.kind &&
                        std::hypot(bullet.velocity.x-velocity.x,bullet.velocity.y-velocity.y)<.015f &&
                        std::hypot(bullet.pos.x-position.x,bullet.pos.y-position.y)<.015f,
                        "Projectile did not follow its telegraphed mount and first flight step");
            }
        }
        require(shot==game.bullets.size(),"A guardian fired extra shots outside its published flight paths");
        if (phase == 1 && game.sector == FinalSector) {
            const auto origin = game.enemies.front().pos;
            const float currentAim = std::atan2(game.player.pos.y - origin.y, game.player.pos.x - origin.x);
            require(std::abs(currentAim - locked.angle) > 0.15f, "Player did not get time to evade the locked shot");
        }
    }
}

// A player that reads the same ships and projectiles the renderer sees. It selects among
// nine keyboard directions and can switch to cruise speed to reach a warned opening.
Input pilot(const Game& game, bool skirtSignal=false) {
    Input input{};
    input.fire = input.focus = true;
    float targetX = game.fieldWidth / 2.0f;
    float targetY = 505.f;
    auto targetCost = [&](const Enemy& enemy) {
        const bool reachable = enemy.pos.y >= 0.0f && enemy.pos.y <= 450.0f;
        return std::abs(enemy.pos.x - game.player.pos.x) * 0.5f -
               std::min(320.0f, enemy.pos.y) * 0.13f + (reachable ? 0.0f : 150.0f);
    };
    if (!game.enemies.empty()) {
        const auto target = std::min_element(game.enemies.begin(), game.enemies.end(),
            [&](const Enemy& a, const Enemy& b) { return targetCost(a) < targetCost(b); });
        targetX = target->pos.x;
    }

    const Vec2 player = game.player.pos;
    // Read the lit rails before looking for a firing lane. Stay in the opening
    // until the slower row has crossed our altitude, even after the tell goes dark.
    const AttackTell* gate = nullptr;
    const auto& last = game.bossDischarge;
    if (last.attack.pattern == AttackPattern::Curtain) {
        const float tailSpeed = last.attack.speed * (last.attack.curtainRows > 1 ? .84f : 1.f);
        if ((game.elapsed - last.firedAt) * tailSpeed < player.y + 28.f)
            gate = &last.attack;
    }
    for (const auto& e : game.enemies) {
        if ((e.kind == EnemyKind::Boss || e.kind == EnemyKind::Midboss) &&
            e.tell.pattern == AttackPattern::Curtain) gate = &e.tell;
    }
    if (gate) targetX = gate->gateX;
    const bool fighting = (game.bossPhase > 0 || game.midbossPhase > 0) && !game.enemies.empty();
    if (fighting) {
        const auto& boss = game.enemies.front();
        const bool winding = boss.tell.pattern == AttackPattern::Signature;
        const auto& score = winding ? boss.tell.signature : boss.sequence;
        const int beat = winding ? 0 : std::clamp(boss.nextBeat, 0, std::max(0, score.beats - 1));
        if (score.kind >= BossSignature::Interference) {
            // Fly toward the marked altitude. Steer around individual rounds
            // on the way, returning to the firing line when a lane opens.
            targetY = score.refugePoint(beat).y;
        } else if (score.kind == BossSignature::Counterflow) {
            targetY = score.gateY(beat);
        }
        if (boss.counter.active()) {
            targetX = boss.counter.exit.x;
            targetY = boss.counter.exit.y;
        }
    }
    // On the road, steer towards a falling bomb case when the rack needs a refill.
    // The normal threat checks still decide whether the approach is safe.
    if (!fighting && game.player.bombs<MaxBombs) {
        const Pickup* supply=nullptr;
        for (const auto& item:game.pickups) {
            if (item.kind==PickupKind::Bomb && item.pos.y>215.f &&
                (!supply || item.pos.y>supply->pos.y)) supply=&item;
        }
        if (supply) {
            targetX=supply->pos.x;
            targetY=std::max(390.f,supply->pos.y);
        }
    }
    // Cross the street at cruise speed to intercept a distant formation. Engage
    // focus when bullets approach, so the pilot can steer between them.
    const auto nearby = [&](const EnemyBullet& b) {
        return std::hypot(b.pos.x - player.x, b.pos.y - player.y) < 100.f;
    };
    if (!fighting && std::abs(targetX - player.x) > 100.f)
        input.focus = std::any_of(game.bullets.begin(), game.bullets.end(), nearby);
    constexpr std::array leads{.045f,.10f,.17f,.25f,.34f,.44f,.55f,.68f};
    struct Threat { Vec2 from, to; float radius, begin, end; };
    std::array<std::vector<Threat>, leads.size()> threats;
    auto forecast = [&](const BarragePath& path, float radius, float windup) {
        for (std::size_t i = 0; i < leads.size(); ++i) {
            const float begin = std::max({i ? leads[i-1] : 0.f, game.player.invulnerable, windup+path.hold});
            const float end = path.extinguishAtBend ? std::min(leads[i],windup+path.hold+path.curveTime) : leads[i];
            if (end <= begin) continue;
            const Vec2 a = path.pointAt(begin-windup), b = path.pointAt(end-windup);
            const float reach = PlayerCruiseSpeed*end+radius+20.f;
            if (std::min(a.x,b.x)<=player.x+reach && std::max(a.x,b.x)>=player.x-reach &&
                std::min(a.y,b.y)<=player.y+reach && std::max(a.y,b.y)>=player.y-reach)
                threats[i].push_back({a,b,radius,begin,end});
        }
    };
    for (const auto& b : game.bullets) {
        forecast({b.pos,b.velocity,b.acceleration,b.curveTime,b.kind,b.turnRate,b.holdTime,b.turnAspect,b.extinguishAtBend},
                 b.radius,0.f);
    }
    if (fighting) {
        const auto& boss = game.enemies.front();
        const auto& battery = boss.battery;
        if (battery.running() && battery.sighted)
            for (int i=0;i<battery.count();++i) forecast(battery.path(i),4.f,battery.fireAt()-battery.age);
        const auto& counter = boss.counter;
        if (counter.active() && !counter.fired)
            for (int i=0;i<counter.count();++i) forecast(counter.path(i),3.5f,counter.windup-counter.age);
    }
    const bool roadFocus = input.focus;
    float bestCost = 1.0e9f;
    for (bool focused : {false,true}) {
        if (!fighting && focused != roadFocus) continue;
        const float steerSpeed = focused ? PlayerFocusSpeed : PlayerCruiseSpeed;
        for (int dx = -1; dx <= 1; ++dx) {
            for (int dy = -1; dy <= 1; ++dy) {
                const float magnitude = std::max(1.0f, std::hypot(float(dx), float(dy)));
                float cost = focused ? 0.f : fighting ? .2f : 1.7f;
                for (std::size_t i = 0; i < leads.size(); ++i) {
                    const float t = leads[i];
                    const float x = std::clamp(player.x + dx / magnitude * steerSpeed * t, 11.0f, game.fieldWidth - 11.0f);
                    const float y = std::clamp(player.y + dy / magnitude * steerSpeed * t, 14.0f, FieldHeight - 15.0f);
                    const float tracking = fighting ? .020f : .012f;
                    cost += (std::abs(x-targetX) + std::abs(y-targetY)) * tracking;
                    if (skirtSignal) {
                        const float separation=std::hypot(x-game.signal.pos.x,y-game.signal.pos.y);
                        cost+=.30f*std::max(0.f,game.signal.radius+16.f-separation);
                    }
                    if (gate) cost += std::max(0.f, std::abs(x - gate->gateX) - gate->gateHalfWidth + 14.f) * .20f;
                    for (const auto& b : threats[i]) {
                        const auto relative = [&](Vec2 p, float time) {
                            return Vec2{p.x-std::clamp(player.x+dx/magnitude*steerSpeed*time,11.f,game.fieldWidth-11.f),
                                        p.y-std::clamp(player.y+dy/magnitude*steerSpeed*time,14.f,FieldHeight-15.f)};
                        };
                        const auto a=relative(b.from,b.begin), z=relative(b.to,b.end);
                        const Vec2 v{z.x-a.x,z.y-a.y};
                        const float u=std::clamp(-(a.x*v.x+a.y*v.y)/std::max(.0001f,v.x*v.x+v.y*v.y),0.f,1.f);
                        const float gap=std::hypot(a.x+u*v.x,a.y+u*v.y)-b.radius-PlayerHitRadius;
                        cost += (std::max(0.f,14.f-gap) + 32.f*std::max(0.f,4.f-gap) + 240.f*std::max(0.f,1.f-gap))*(1.f-t);
                    }
                    for (const auto& e : game.enemies) {
                        const float speed = e.kind == EnemyKind::Scout ? 88.0f : (e.retreat ? 135.0f : 0.0f);
                        const float gap = std::hypot(x - e.pos.x, y - e.pos.y - speed * t) - e.radius;
                        cost += std::max(0.0f, 26.0f - gap) * (0.75f - t);
                    }
                }
                if (cost < bestCost) {
                    bestCost = cost;
                    input.focus = focused;
                    input.moveX = float(dx);
                    input.moveY = float(dy);
                }
            }
        }
    }
    input.bomb = game.player.deathbombTime > 0.f && game.player.bombs > 0;
    return input;
}

Input flyStoryRoute(const Game& game, StoryState route) {
    const auto& signal = game.signal;
    const bool collect = signal.kind == SignalKind::Carriage ? route.carriageVoice : route.gateLink;
    const bool receiving = !game.midbossActive() && signal.kind != SignalKind::None && signal.confirmed==0.f && signal.expired==0.f;
    auto input = pilot(game, receiving && !collect);
    if (!receiving) return input;
    const float dx = signal.pos.x - game.player.pos.x, dy = signal.pos.y - game.player.pos.y;
    const float distance = std::hypot(dx, dy);
    if (!collect) {
        if (distance <= signal.radius + PlayerCruiseSpeed * Tick) input.focus = false;
        return input;
    }
    input.focus = distance < signal.radius * 0.8f;
    const float step = Tick * (input.focus ? PlayerFocusSpeed : PlayerCruiseSpeed);
    const float scale = std::max(step, distance);
    input.moveX = dx / scale;
    input.moveY = dy / scale;
    return input;
}

void checkPartialSync(Game game) {
    const SignalObjective signal = game.signal;
    Input pause{};
    pause.pause = true;
    game.update(Tick, pause);
    require(game.screen == Screen::Paused, "Pausing during sync failed");
    Input focus{};
    focus.focus = true;
    for (int i = 0; i < 90; ++i) game.update(Tick, focus);
    require(game.signal.progress == signal.progress, "Sync completed or decayed while paused");

    const float priorWidth = game.fieldWidth;
    game.setFieldWidth(priorWidth * 0.75f);
    game.setFieldWidth(0);
    require(std::abs(game.signal.pos.x - signal.pos.x * 0.75f) < 0.02f && game.signal.pos.y == signal.pos.y &&
            game.signal.radius == signal.radius && game.signal.progress == signal.progress,
            "Window resize lost the signal lane, radius or partial charge");
    game.update(Tick, pause);
    reentry_tests::finishCountdown(game);
    for (int i = 0; i < 8; ++i) game.update(Tick, {});
    require(game.signal.progress == signal.progress && !game.signal.syncing, "A brief release discarded partial sync");
    Game recovered = game;
    recovered.update(Tick, focus);
    require(recovered.signal.syncing && recovered.signal.progress > signal.progress, "Focus did not resume from saved charge");
    for (int i = 0; i < 40; ++i) game.update(Tick, {});
    require(game.signal.progress < signal.progress, "Unattended partial charge never decayed");
}

void checkSignalRoute(float width, StoryState route) {
    Game game;
    game.setFieldWidth(width);
    start(game);
    struct Reception { bool appeared{}, expired{}, checkedPartial{}; int ticks{}, acquisitions{}; };
    std::array<Reception, FinalSector> receptions{};
    for (int i = 0; i < CampaignTickLimit && game.screen != Screen::Victory; ++i) {
        if (game.screen == Screen::SectorClear) game.update(Tick,{.start=true});
        if (game.screen == Screen::Dialogue) {
            if (!game.midbossActive())
                require(game.story.carriageVoice == (game.sector >= 2 && route.carriageVoice) &&
                        game.story.gateLink == (game.sector >= 4 && route.gateLink),
                        "Pre-boss dialogue did not receive the signal outcome of this flight");
            readBriefing(game);
            if (game.screen == Screen::Victory) break;
        }
        require(game.screen == Screen::Playing, "Signal route ended before victory");
        game.update(Tick, flyStoryRoute(game, route));
        auto& receipt = receptions[game.sector - 1];
        const auto& s = game.signal;
        if (s.kind == SignalKind::None) {
            require(std::none_of(game.events.begin(), game.events.end(), [](const Event& e) {
                return e.kind == EventKind::SignalAcquired;
            }), "Flight emitted a success event without an active signal");
            continue;
        }
        require((s.kind == SignalKind::Carriage && game.sector == 2) ||
                (s.kind == SignalKind::Sluice && game.sector == 4), "Signal appeared on the wrong stage");
        require(game.sectorTime >= SignalOpen && (game.sectorTime < SignalClose || s.expired > 0 || s.confirmed > 0),
                "Signal became available outside the interaction window");
        if (!receipt.appeared) {
            require(game.sectorTime < SignalOpen + 2 * Tick && s.pos.x >= s.radius &&
                    s.pos.x + s.radius <= game.fieldWidth && s.pos.y >= s.radius && s.pos.y + s.radius <= FieldHeight,
                    "Signal missed its opening time or spawned outside the playable field");
            require((s.pos.x < 0.5f * game.fieldWidth) == (s.kind == SignalKind::Carriage),
                    "Carriage and sluice signals lost their distinct flight lanes");
            receipt.appeared = true;
        }
        if (s.syncing) {
            require(game.player.focused && std::hypot(game.player.pos.x - s.pos.x, game.player.pos.y - s.pos.y) <= s.radius,
                    "Signal charged while out of range or out of focus");
            ++receipt.ticks;
        }
        if (!receipt.checkedPartial && s.progress >= 0.3f && s.progress < 1.0f) {
            checkPartialSync(game);
            receipt.checkedPartial = true;
        }
        if (s.expired > 0) {
            require(game.sectorTime >= SignalClose && s.progress == 0 && s.confirmed == 0 && !s.syncing,
                    "Missed signal kept charging or appeared confirmed");
            receipt.expired = true;
        }
        for (const auto& event : game.events) {
            if (event.kind != EventKind::SignalAcquired) continue;
            ++receipt.acquisitions;
            require((s.kind == SignalKind::Carriage ? game.story.carriageVoice : game.story.gateLink) &&
                    s.confirmed > 0 && s.progress == 1.0f && s.expired == 0 &&
                    event.pos.x == s.pos.x && event.pos.y == s.pos.y &&
                    (receipt.ticks + 1) * Tick >= SignalHold - 0.001f,
                    "Flight confirmed a signal without the required hold or at the wrong position");
        }
    }
    require(game.screen == Screen::Victory && game.story.carriageVoice == route.carriageVoice &&
            game.story.gateLink == route.gateLink, "Ending received different outcomes from those flown");
    for (const int sector : {2, 4}) {
        const auto& receipt = receptions[sector - 1];
        const bool collected = sector == 2 ? route.carriageVoice : route.gateLink;
        require(receipt.appeared && receipt.expired == !collected && receipt.acquisitions == int(collected) &&
                receipt.checkedPartial == collected, "Optional signal was omitted, duplicated, or resolved incorrectly");
    }
    start(game);
    require(game.screen == Screen::Playing && game.sector == 1 && game.sectorTime == 0.f &&
            !game.story.carriageVoice && !game.story.gateLink && game.signal.kind == SignalKind::None,
            "Retry preserved a previous route's signal or story flags");
}

void checkBossWait(Game game) {
    // Wait longer than a full road without attacking. Isolate progression from player survival.
    const int maxHp = game.enemies.front().maxHp;
    const int number = game.sector;
    game.player.invulnerable = SectorDuration + 5.f;
    for (int tick = 0; tick < (SectorDuration + 1.f) / Tick; ++tick) game.update(Tick, {});
    require(game.screen == Screen::Playing && game.sector == number && game.bossPhase == 1 && game.enemies.size() == 1 &&
            game.enemies.front().hp == maxHp, "Boss lost health or progressed without player attacks");
}

void checkFloodgate(Game game, AttackTell warning) {
    require(warning.curtainRows == 1 && warning.gateHalfWidth > 64.0f && warning.duration >= 0.65f &&
            warning.gateX >= warning.gateHalfWidth && warning.gateX + warning.gateHalfWidth <= game.fieldWidth,
            "Floodgate did not teach a wider, well-telegraphed lane before the double boss gate");
    require(countEvent(game, EventKind::CurtainWarning) == 1, "Relay did not announce the first frame of its curtain");
    // Observe the uninterrupted attack. An upgraded salvo already in flight can destroy the relay.
    game.shots.clear();
    for (int tick = 0; tick < 90; ++tick) {
        game.update(Tick, {});
        require(countEvent(game, EventKind::CurtainWarning) == 0, "Relay repeated the cue for the same gate");
        bool left = false, right = false;
        for (const EnemyBullet& bullet : game.bullets) {
            if (bullet.kind != BulletKind::Diamond || std::abs(bullet.velocity.x) > 0.01f ||
                bullet.velocity.y <= 0.0f || bullet.pos.y >= 0.0f) continue;
            const float offset = bullet.pos.x - warning.gateX;
            require(std::abs(offset) >= warning.gateHalfWidth - 0.01f, "Floodgate fired inside the marked safe lane");
            left |= offset < 0.0f;
            right |= offset > 0.0f;
        }
        if (left && right) return;
    }
    require(false, "The floodgate relay never fired its announced curtain");
}

void checkPractice() {
    Game game;
    game.setFieldWidth(795.f);
    for (int number = 1; number <= FinalSector; ++number) {
        game.screen = Screen::PracticeSelect;
        game.practiceSector = number;
        start(game);
        require(game.practice && game.sector == number && game.practiceSector == number &&
                game.fieldWidth == 795.f && game.screen == Screen::Playing && game.sectorTime == 0.f &&
                game.player.score == 0 && game.elapsed == 0 && game.player.bombs == 3 &&
                countEvent(game, EventKind::SectorChange) == 1, "Practice selector granted skipped stages or resources");
        bool signalAcquired = false;
        int phases = 0, briefings = 0, defeats = 0, midContacts = 0, midDefeats = 0;
        float firstArrival = 0.0f;
        const int timeLimit = 90 + 60 * (midbossFor(number).phases + bossFor(number).phases);
        for (int tick = 0; tick < timeLimit * 60 && game.screen != Screen::PracticeClear; ++tick) {
            if (game.screen == Screen::Dialogue) {
                if (game.midbossActive())
                    require(++midContacts == 1 && briefings == 0, "Practice repeated or misplaced a midboss");
                else
                    require(!game.epilogue && ++briefings == 1 && midDefeats == 1 && atEndOfApproach(game),
                            "Practice skipped its approach or repeated a boss conversation");
                readBriefing(game);
            } else {
                require(game.screen == Screen::Playing, "Practice ended before the selected boss was defeated");
                game.update(Tick, flyStoryRoute(game, {true,true}));
            }
            if (game.elapsed < RadioWindow)
                require(game.enemies.empty() && game.bullets.empty(), "Practice spawned threats in its opening runway");
            if (firstArrival == 0.0f && !game.enemies.empty()) firstArrival = game.elapsed;
            require(game.sector == number && countEvent(game, EventKind::Victory) == 0 &&
                    countEvent(game, EventKind::SectorChange) == 0, "Practice advanced the campaign or emitted an ending");
            require(!game.story.carriageVoice && !game.story.gateLink, "Practice unlocked a campaign story branch");
            signalAcquired |= countEvent(game, EventKind::SignalAcquired) != 0;
            phases += static_cast<int>(std::count_if(game.events.begin(),game.events.end(),[](const Event& e) {
                return e.kind==EventKind::BossPhase && e.impactTarget!=EnemyKind::Midboss;
            }));
            defeats += countEvent(game, EventKind::BossDown);
            midDefeats += countEvent(game, EventKind::MidbossDown);
        }
        if (game.screen != Screen::PracticeClear)
            std::cerr << "Practice " << number << " at time limit: midboss " << game.midbossPhase
                      << ", boss " << game.bossPhase << ", lives " << game.player.lives << '\n';
        require(game.screen == Screen::PracticeClear && countEvent(game, EventKind::PracticeClear) == 1 &&
                game.player.lives > 0 && midContacts == 1 && midDefeats == 1 &&
                briefings == 1 && defeats == 1 && phases == bossFor(number).phases,
                "Practice did not finish after defeating the selected boss");
        require(music::selectedTrack(game) == RoadThemes.at(number - 1), "Practice results kept the battle or campaign ending music");
        require(std::abs(firstArrival - RadioWindow) < Tick * 2.0f, "Practice road opened at a different time from the campaign");
        require(signalAcquired == (number == 2 || number == 4), "Practice omitted its optional flight mechanic");
        const float completeTime = game.elapsed;
        game.update(.25f, {});
        require(game.elapsed == completeTime && game.events.empty(), "Practice result repeated or resumed the stage");
        start(game);
        require(game.practice && game.practiceSector == number && game.sector == number && game.player.score == 0 &&
                game.screen == Screen::Playing && game.sectorTime == 0.f &&
                game.player.bestGrazeChain == 0 && game.bossPhase == 0, "Practice clear retried the wrong stage or kept its score");
        approachBoss(game);
        readBriefing(game);
        while (game.bossIntro.active()) game.update(.25f, {});
        game.player.invulnerable = 0;
        game.player.lives = 1;
        game.player.bombs = 0;
        game.bullets.push_back({game.player.pos, {}, BulletKind::Orb, 4.f});
        game.update(Tick, {});
        require(game.screen == Screen::GameOver && countEvent(game, EventKind::BossDown) == 0,
                "Losing the last ship during a boss fight incorrectly cleared the stage");
        require(music::selectedTrack(game) == music::VoicesMusic, "Game over kept playing the boss theme");
        start(game);
        require(game.practice && game.sector == number && game.screen == Screen::Playing && game.player.lives == 3 &&
                game.sectorTime == 0.f,
                "After losing, practice restarted in the campaign or kept spent stock");
        require(music::selectedTrack(game) == RoadThemes.at(number - 1), "Practice retry did not restore its district theme");
    }
    game.startPractice(0);
    require(game.practiceSector == 1, "Practice accepted a stage before the campaign");
    game.startPractice(ExtraSector + 1);
    require(game.practiceSector == ExtraSector && game.extra, "Practice accepted a stage after Extra");
    game.update(Tick, {.pause=true});
    game.update(Tick, {.menu={.back=true}});
    require(game.screen == Screen::PracticeSelect && !game.extra && game.practiceSector == ExtraSector,
            "Leaving Extra practice lost the selected district or leaked its flight rules");
    game.update(Tick, {.menu={.back=true}});
    require(game.screen == Screen::Title && !game.practice, "Practice district selection did not return to the title");
    start(game);
    require(!game.practice && game.sector == 1 && game.screen == Screen::Playing && countEvent(game, EventKind::Start) == 1,
            "Launching from the title still started practice");
}

struct BulletDensity { std::size_t median{}, peak{}; };

std::vector<std::size_t> measureRoadFormation(int sector, float width) {
    Game observer;
    observer.setFieldWidth(width);
    observer.startPractice(sector);
    const Vec2 station = observer.player.pos;
    std::vector<std::size_t> samples;
    for (int frame = 0; frame < 150 * 60; ++frame) {
        if (observer.screen == Screen::Dialogue) {
            if (!observer.midbossActive()) return samples;
            readBriefing(observer);
        }
        // A stationary spectator sees the same formations regardless of pilot upgrades or kill speed.
        Input input{};
        if (observer.midbossActive()) input = pilot(observer);
        else observer.player.pos = station;
        observer.player.invulnerable = 2.f;
        const float before = observer.sectorTime;
        observer.update(Tick, input);
        if (observer.sectorTime > before && observer.sectorTime >= RadioWindow && observer.sectorTime < SectorDuration)
            samples.push_back(observer.bullets.size());
    }
    throw std::runtime_error("The observer never reached the end of the road");
}

template<std::size_t N>
std::array<BulletDensity, N> reportDensity(const char* group, std::array<std::vector<std::size_t>, N>& counts) {
    std::array<BulletDensity, N> result{};
    std::cout << "\n  " << group << " median/peak:";
    for (std::size_t i = 0; i < N; ++i) {
        auto& samples = counts[i];
        require(!samples.empty(), "An encounter had no active frames to sample");
        std::sort(samples.begin(), samples.end());
        result[i] = {samples[samples.size() / 2], samples.back()};
        std::cout << " " << result[i].median << "/" << result[i].peak;
    }
    return result;
}

void checkFullClear(float width) {
    Game game;
    game.setFieldWidth(width);
    start(game);
    int sectors = 1, carriageRelights = 0;
    bool gate = false, crossingFan = false, victoryEvent = false;
    bool sawWithdrawal = false;
    int decoded = 0;
    std::array<int, FinalSector> conversations{}, phases{}, defeats{};
    std::array<int, FinalSector> midContacts{}, midDefeats{};
    std::array<bool, FinalSector> roadWaves{};
    std::array<std::vector<std::size_t>, FinalSector> roadCounts, bossCounts;
    std::array<std::vector<std::size_t>, bossFor(FinalSector).phases> sentinelCounts;
    int lastTotal=0;
    for (int tick = 0; tick < CampaignTickLimit && game.screen != Screen::Victory; ++tick) {
        const auto before = game.player;
        if (game.screen == Screen::SectorClear) {
            require(game.sectorScore()==game.player.score-lastTotal && game.sectorScore()>0,
                    "District tally displayed a cumulative or empty score");
            lastTotal=game.player.score;
            game.update(Tick,{.start=true});
        } else if (game.screen == Screen::Dialogue) {
            if (game.midbossActive()) {
                require(++midContacts[game.sector-1] == 1 && conversations[game.sector-1] == 0,
                        "Midboss called twice or after the guardian");
            } else if (!game.epilogue) {
                require(++conversations[game.sector-1] == 1 && atEndOfApproach(game) &&
                        game.bossPhase == 0 && hasRadioBoss(game) && game.shots.empty() && game.bullets.empty(),
                        "Boss conversation began too early, repeated, or overlapped combat");
            }
            readBriefing(game);
        } else {
            require(game.screen == Screen::Playing, "Campaign flight ended before the epilogue");
            const auto bulletsBefore = game.bullets.size();
            const bool hadThreats = !game.enemies.empty() || bulletsBefore > 0;
            game.update(Tick, pilot(game));
            if (game.withdrawing) {
                sawWithdrawal = true;
                require(game.bullets.size() <= bulletsBefore && countEvent(game, EventKind::EnemyShot) == 0,
                        "A hostile fired during withdrawal");
                for (const Enemy& enemy : game.enemies)
                    require(enemy.tell.pattern == AttackPattern::None, "A withdrawing hostile signalled another attack");
            }
            if (game.screen == Screen::Dialogue && !game.epilogue && !game.midbossActive())
                require(!hadThreats || countEvent(game, EventKind::Bomb) || countEvent(game, EventKind::Deathbomb) ||
                        game.sectorTime >= SectorDuration + WithdrawalLimit,
                        "The boss opened its channel before the sky was clear");
        }
        require(game.sector >= 1 && game.sector <= FinalSector, "Sector index left the campaign");
        const int stage = game.sector - 1;
        if (game.sectorTime < RadioWindow) {
            require(game.enemies.empty() && game.bullets.empty() && game.bossPhase == 0,
                    "Hostiles or a boss phase appeared during a sector's safe radio window");
        } else if (game.screen == Screen::Playing && game.bossPhase > 0 && game.finale == 0.0f && !game.midbossActive() &&
                   game.departure==0.f && !game.withdrawing && !game.bossIntro.active()) {
            bossCounts[stage].push_back(game.bullets.size());
            if (game.sector == FinalSector && game.phaseBreak == 0.f && !game.enemies.front().techniqueActive)
                sentinelCounts.at(game.bossPhase - 1).push_back(game.bullets.size());
        }
        if (game.bossPhase == 0 && !game.midbossActive() && game.screen == Screen::Playing) {
            for (const Enemy& enemy : game.enemies) {
                require(enemy.kind != EnemyKind::Boss, "Boss spawned before its confrontation");
                roadWaves[stage] = true;
                if (game.sector != 4) continue;
                if (!gate && enemy.kind == EnemyKind::Relay && enemy.tell.pattern == AttackPattern::Curtain) {
                    checkFloodgate(game, enemy.tell);
                    gate = true;
                }
                if (enemy.kind == EnemyKind::Lancer && enemy.tell.pattern == AttackPattern::Fan) crossingFan = true;
            }
        }
        for (const Event& event : game.events) {
            if (event.kind == EventKind::MidbossDown)
                require(midContacts[stage] == 1 && ++midDefeats[stage] == 1 && conversations[stage] == 0,
                        "Midboss defeat did not fall between its own radio call and the guardian");
            if (event.kind == EventKind::SectorChange) {
                require(game.sector == ++sectors && defeats[stage-1] == 1, "Sector advanced without defeating the preceding boss");
                require(music::selectedTrack(game) == RoadThemes.at(stage), "The next district inherited the previous boss theme");
                require(game.screen == Screen::Playing && game.sectorTime == 0.f && game.bossPhase == 0 &&
                        !game.bossIntro.active() && game.bossIntro.flightDistance() == 0.f &&
                        game.bossIntro.cameraBlend() == 0.f && game.bossIntro.flightSpeed() == 0.f &&
                        game.player.power == before.power && game.player.lives == before.lives &&
                        game.player.bombs == std::min(MaxBombs, before.bombs + 1) && game.player.score == before.score &&
                        game.sectorScore()==0 && game.player.pos.y>FieldHeight,
                        "Stage transition paused flight, carried the old clock or lost the player's equipment");
                Game nextStage = game;
                Input fly{}; fly.fire = true; fly.moveX = (game.player.pos.x < width * .5f ? 1.f : -1.f);
                while(nextStage.arrival>0.f) {
                    const float y=nextStage.player.pos.y;
                    nextStage.update(Tick,fly);
                    require(nextStage.player.pos.y<=y && nextStage.shots.empty() && nextStage.enemies.empty(),
                            "Arrival skipped the fly-in or enabled combat before settling");
                }
                nextStage.update(Tick,fly);
                require(nextStage.sectorTime>0.f && nextStage.player.pos.x!=game.player.pos.x && !nextStage.shots.empty(),
                        "Next district failed to hand steering and weapons back after entry");
            }
            if (event.kind == EventKind::BossPhase && event.impactTarget!=EnemyKind::Midboss) {
                require(music::selectedTrack(game) == BossThemes.at(stage), "A new attack phase switched out the boss theme");
                require(conversations[stage] == 1 && game.bossPhase == ++phases[stage],
                        "Boss phase order skipped or repeated a phase");
                require(game.phaseBreak > 1.0f && game.bullets.empty(), "Boss phase transition did not clear the field");
                if (game.bossPhase == 1 && width == WideTestField) checkBossWait(game);
                if (width == WideTestField) checkBossTell(game);
            }
            if (event.kind == EventKind::BossDown) {
                ++defeats[stage];
                require(phases[stage] == bossFor(game.sector).phases && defeats[stage] == 1 &&
                        game.screen == Screen::Playing && game.finale > 0.f && game.enemies.empty(),
                        "A boss survived its defeat event or the battle skipped a phase");
                if (game.sector < FinalSector)
                    require(music::selectedTrack(game) == BossThemes.at(stage), "A district's victory explosions cut off its boss theme");
            }
            if (event.kind == EventKind::PhaseDecoded) ++decoded;
            if (event.kind == EventKind::ViaductPowerRestored) {
                const float age = BossFinale - game.finale;
                require(game.sector == 2 && defeats[stage] == 1 && ++carriageRelights == 1 &&
                        age >= ViaductRelightTime - .00001f && age < ViaductRelightTime + Tick + .00001f,
                        "The carriage contactor missed its first bank of lights");
            }
            if (event.kind == EventKind::Victory) victoryEvent = true;
        }
    }
    require(sawWithdrawal, "No district waited for threats to withdraw");
    require(carriageRelights == 1, "The viaduct closed without restoring power to the carriage");
    require(game.epilogue, "The campaign clear skipped its closing conversation");
    require(game.screen == Screen::Victory && victoryEvent && sectors == FinalSector,
            "Pilot could not clear the campaign and finish the epilogue");
    int available = 0;
    for (const auto& guardian : districtBosses) available += guardian.phases;
    for (const auto& interceptor : districtMidbosses) available += interceptor.phases;
    require(game.phaseSeal.attempted == available && game.phaseSeal.taken == decoded,
            "Campaign results lost a decoded phase between districts");
    for (int i = 0; i < FinalSector; ++i)
        require(roadWaves[i] && midContacts[i] == 1 && midDefeats[i] == 1 && conversations[i] == 1 &&
                phases[i] == bossFor(i+1).phases && defeats[i] == 1,
                "A stage omitted its road, confrontation or boss defeat");
    require(gate && crossingFan, "Fourth stage lost its floodgate relay or flanking fan attack");
    require(game.player.score > 10000 && game.player.lives > 0, "Clear did not award score or preserve a surviving player");
    std::cout << "Width " << width;
    for (int i = 0; i < FinalSector; ++i) roadCounts[i] = measureRoadFormation(i + 1, width);
    const auto roads = reportDensity("Roads", roadCounts);
    const auto bosses = reportDensity("Bosses", bossCounts);
    const auto sentinel = reportDensity("Sentinel ordinary barrages", sentinelCounts);
    std::cout << std::endl;
    require(roads[0].median < roads[1].median && roads[1].median < roads[2].median &&
            roads[0].median < roads[3].median && roads[0].median < roads[4].median,
            "The approach waves lost their introductory difficulty ramp");
    require(roads[3].median < bosses.back().median && roads[3].peak < bosses.back().peak,
            "Sentinel fight lost its sustained escalation from the floodgate approach");
    require(sentinel[2].peak > roads[0].peak && sentinel.back().peak > sentinel[2].peak &&
            sentinel.back().median > sentinel.front().median,
            "The late normal barrages no longer escalate beyond the opening volleys");
    if (width == WideTestField) {
        // Score ordinary fire per bar. Memory cues, valve holds and the time
        // between named-move discharges are measured by the evasion checks.
        require(std::all_of(sentinel.begin(),sentinel.end(),[](auto counts){return counts.median>=65;}) &&
                bosses.back().peak>=155, "A final boss bar lost its sustained overlapping normal volleys");
    }
    std::cout << "Cleared in " << game.elapsed << " s with " << game.player.lives
              << " lives, " << game.player.grazes << " grazes and " << game.player.score << " points.\n";
    start(game);
    require(game.screen == Screen::Playing && game.sector == 1 && game.bossPhase == 0 && game.elapsed == 0.0f && game.player.score == 0 &&
            game.player.lives == 3 && game.player.bombs == 3 && game.fieldWidth == width,
            "Restarting after victory carried progress into the new campaign");
}

void checkDifficultySelection() {
    Input confirm{}, right{}, left{};
    confirm.start = true;
    right.menu.direction = 1;
    left.menu.direction = -1;
    for (Difficulty level : allDifficulties) {
        for (bool practice : {false, true}) {
            Game game;
            if (practice) {
                Input training{}, stage{};
                training.menu.openPractice = true;
                stage.menu.practiceStage = 3;
                game.update(Tick, training);
                game.update(Tick, stage);
            } else game.update(Tick, confirm);
            Input row{};
            row.menu.difficulty = level;
            game.update(Tick, row);
            require(game.screen == Screen::DifficultySelect && game.difficulty == level && game.elapsed == 0.f,
                    "Clicking a difficulty did not select it in place");
            game.update(Tick, confirm);
            require(game.screen == Screen::PilotSelect, "Difficulty confirmation skipped the pilot");
            start(game);
            require(game.screen == Screen::Playing && game.practice == practice && game.difficulty == level &&
                    game.sector == (practice ? 3 : 1), "Launch lost the selected difficulty, mode or district");
            row.menu.difficulty = Difficulty::Normal;
            game.update(Tick, row);
            game.screen = practice ? Screen::PracticeClear : Screen::GameOver;
            start(game);
            require(game.screen == Screen::Playing && game.difficulty == level && game.sector == (practice ? 3 : 1),
                    "Retry changed the difficulty or district");
        }
    }
    Game list;
    list.update(Tick, confirm);
    list.update(Tick, left);
    list.update(Tick, left);
    require(list.difficulty == Difficulty::Easy, "Moving above Easy wrapped the difficulty list");
    for (int i = 0; i < 6; ++i) list.update(Tick, right);
    require(list.difficulty == Difficulty::Ultimate, "Moving below Ultimate wrapped the difficulty list");
}

void checkPilotSelection() {
    Game game;
    game.pilot = Pilot::Kohaku; // Restored from a previous session.
    Input confirm{}, next{}, back{}, training{}, tab{}, row{};
    confirm.start = true;
    next.menu.direction = 1;
    back.menu.back = true;
    training.menu.openPractice = true;
    tab.menu.pilot = pilotForCommand(pilotCommand(Pilot::Nagi));
    choosePracticeRow(row.menu,practiceShortcut(3),1);

    game.update(Tick, next);
    require(game.screen == Screen::Title && game.pilot == Pilot::Kohaku && game.titleAction==TitleAction::Extra,
            "Moving down to Extra changed the saved pilot");
    game.update(Tick,{.menu={.direction=-1}});
    game.update(Tick, confirm);
    require(game.screen == Screen::DifficultySelect && music::selectedTrack(game) == music::CelticDanmaku,
            "Campaign skipped difficulty selection or dropped the menu music");
    game.update(Tick, {});
    game.update(Tick, confirm);
    require(game.screen == Screen::PilotSelect && !game.practice && game.pilot == Pilot::Kohaku,
            "Campaign roster did not retain the saved pilot");
    game.update(Tick, next);
    require(game.pilot == Pilot::Shion && game.elapsed == 0.f, "Roster direction failed or started the flight clock");
    game.update(Tick, back);
    require(game.screen == Screen::DifficultySelect, "Roster back skipped difficulty");
    game.update(Tick, back);
    require(game.screen == Screen::Title && game.pilot == Pilot::Shion, "Backing out of campaign roster lost the selection");

    game.update(Tick, training);
    require(game.screen == Screen::PracticeSelect, "Practice did not open the stage list first");
    game.update(Tick, row);
    require(game.screen == Screen::DifficultySelect && game.practice && game.practiceSector == 3,
            "Stage row skipped difficulty or lost the requested stage");
    game.update(Tick, confirm);
    game.update(Tick, tab);
    require(game.pilot == Pilot::Nagi && game.screen == Screen::PilotSelect, "Clicking a pilot tab launched a flight");
    game.update(Tick, back);
    require(game.screen == Screen::DifficultySelect, "Practice roster lost its return to difficulty");
    game.update(Tick, back);
    require(game.screen == Screen::PracticeSelect && game.practiceSector == 3, "Practice roster lost the selected stage on back");
    game.update(Tick, next);
    game.update(Tick, confirm);
    game.update(Tick, confirm);
    require(game.screen == Screen::DifficultySelect && game.practiceSector == 4, "Held confirm launched a practice flight");
    game.update(Tick, {});
    game.update(Tick, confirm);
    game.update(Tick, next);
    game.update(Tick, confirm);
    require(game.screen == Screen::Playing && game.practice && game.sector == 4 && game.pilot == Pilot::Kohaku &&
            countEvent(game, EventKind::SectorChange) == 1, "Confirmed practice used the wrong stage or pilot");
    game.screen = Screen::GameOver;
    start(game);
    require(game.practice && game.sector == 4 && game.pilot == Pilot::Kohaku && game.screen == Screen::Playing,
            "Practice retry reopened a menu or changed pilot");

    Game campaign;
    campaign.update(Tick, training);
    campaign.update(Tick, back);
    require(campaign.screen == Screen::Title && !campaign.practice, "Leaving the stage list retained practice mode");
    campaign.update(Tick, confirm);
    campaign.update(Tick, {});
    campaign.update(Tick, confirm);
    next.menu.direction = -1;
    campaign.update(Tick, next);
    campaign.update(Tick, confirm);
    readPrologue(campaign);
    require(!campaign.practice && campaign.sector == 1 && campaign.pilot == Pilot::Shion &&
            countEvent(campaign, EventKind::Start) == 1, "Campaign confirm launched the wrong flight");
    campaign.screen = Screen::Victory;
    start(campaign);
    require(!campaign.practice && campaign.pilot == Pilot::Shion && campaign.screen == Screen::Playing,
            "Campaign retry reopened the roster or lost the selected pilot");
}
}  // namespace

int main() {
    try {
        checkMusicLoopMetadata();
        checkShieldGlass();
        checkDistrictBulletShells();
        neon::extraFlightChecks::check();
        neon::expressChecks::check();
        neon::districtContinueChecks::check();
        neon::tape_tests::check();
        checkMusicTransitions();
        checkMenuGeometry();
        neon::language_tests::check();
        checkFlightTraining();
        checkRelayCourse();
        test_flight_checks::check();
        flight_pacing_tests::check();
        district_street_tests::check();
        checkRadioPlayback();
        reentry_tests::check();
        encounter_practice_tests::check();
        checkMenuFeedback();
        checkControlsAndDamage();
        checkItemDrops();
        checkScoreExtends();
        checkPowerWeapons();
        checkPilotWeapons();
        checkPilotPreview();
        checkSeekerAcquisition();
        checkPilotBossDamage();
        checkGrazeChain();
        rain_collection_tests::check();
        wing_volley_tests::check();
        contact_review_tests::check();
        intermission_tests::check();
        neon::arcade_tests::check();
        checkDeathbomb();
        rescue_tests::check();
        practice_return_tests::check();
        flight_report_tests::check();
        checkPilotBombs();
        checkMidbossExit();
        checkBarrageLight();
        checkStreamPorts();
        checkCounterPorts();
        checkProjectileWake();
        checkInterceptorWake();
        checkSweptShots();
        checkSweptDrone();
        checkShotImpact();
        checkPractice();
        checkResize();
        checkOpeningPace();
        checkEnemyAttackCues();
        checkCombatAudio();
        checkPassSpeed();
        neon::boss_pattern_tests::check();
        neon::boss_health_tests::check();
        neon::districtBatteryTests::check();
        neon::half_bar_tests::check();
        neon::encoreEncounterTests::check();
        neon::drawnResizeTests::check();
        neon::railWingEncoreTests::check();
        neon::spireTideEncoreTests::check();
        neon::observatoryTests::check();
        neon::signatureCounterTests::check();
        neon::observatoryNormalTests::check();
        neon::cathedralEncoreTests::check();
        neon::cathedralPressTests::check();
        neon::rail_action_tests::check();
        neon::interception_journal_tests::check();
        neon::phase_seal_tests::check();
        neon::boss_signature_tests::check();
        neon::hound_tide_tests::check();
        neon::late_barrage_tests::check();
        neon::late_barrage_tests::checkRepeatedWarnings();
        neon::midboss_tests::check();
        checkStoryBranches();
        checkSignalRoute(WideTestField, {});
        checkSignalRoute(FieldWidth, {true, false});
        checkSignalRoute(FieldWidth, {false, true});
        checkSignalRoute(WideTestField, {true, true});
        checkDialogueReveal();
        checkRadioCameraEntry();
        checkEarlyRadioReturn();
        checkBossIntroduction();
        checkFinale();
        checkDifficultySelection();
        neon::difficulty_combat_tests::check();
        neon::flight_record_tests::check();
        neon::binding_tests::check();
        checkPilotSelection();
        checkFullClear(WideTestField);
        checkFullClear(FieldWidth);
    } catch (const std::exception& error) {
        std::cerr << "Gameplay test failed: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
