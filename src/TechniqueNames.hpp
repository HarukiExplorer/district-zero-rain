#pragma once

#include "BossBarrage.hpp"
#include "Language.hpp"
#include "DistrictBosses.hpp"
#include "GuardianScore.hpp"
#include <array>
#include <string_view>

namespace neon {

// Indexed by the signature ID written into flight records, including the original twelve IDs.
struct SignatureEntry { int sector; Phrase title; };
inline constexpr std::array signatureEntries{
    SignatureEntry{0,{"",""}},
    SignatureEntry{1,{"複線遮断","Double Barrier"}},
    SignatureEntry{2,{"双翼降下","Twin Dive"}},
    SignatureEntry{3,{"中継反響","Relay Echo"}},
    SignatureEntry{4,{"逆流放水","Backflow"}},
    SignatureEntry{5,{"交差印章","Crossed Seal"}},
    SignatureEntry{3,{"交差搬送波","Crossed Waves"}},
    SignatureEntry{3,{"反射走査","Reflected Scan"}},
    SignatureEntry{4,{"噴上水路","Rising Channel"}},
    SignatureEntry{4,{"渦潮","Maelstrom"}},
    SignatureEntry{5,{"薔薇窓","Rose Window"}},
    SignatureEntry{5,{"余白転写","Margin Print"}},
    SignatureEntry{3,{"偏移周波","Doppler Shift"}},
    SignatureEntry{3,{"位相階段","Phase Steps"}},
    SignatureEntry{4,{"逆圧吸管","Siphon"}},
    SignatureEntry{4,{"段波越流","Tidal Bore"}},
    SignatureEntry{5,{"折丁の翼","Folded Wings"}},
    SignatureEntry{5,{"振り香炉","Swinging Censer"}},
    SignatureEntry{5,{"天窓の瞳","Eye of the Vault"}},
    SignatureEntry{5,{"朱線校閲","Redline Review"}},
    SignatureEntry{5,{"終止の署名","Final Stroke"}},
    SignatureEntry{2,{"鋏降下","Scissor Dive"}},
    SignatureEntry{4,{"返し波","Backwash"}},
    SignatureEntry{1,{"閉塞腕","Signal Arm"}},
    SignatureEntry{1,{"転轍交差","Switchback"}},
    SignatureEntry{2,{"黒翼横滑り","Raven Slip"}},
    SignatureEntry{1,{"改札入鋏","Ticket Punch"}},
    SignatureEntry{1,{"切取線","Perforation"}},
    SignatureEntry{1,{"折返し券","Return Fare"}},
    SignatureEntry{2,{"一本渡り","High Wire"}},
    SignatureEntry{2,{"たわみ綱","Slack Line"}},
    SignatureEntry{2,{"釣合錘","Counterweight"}},
    SignatureEntry{3,{"双叉共鳴","Twin Resonance"}},
    SignatureEntry{3,{"うなり音","Beat Frequency"}},
    SignatureEntry{3,{"倍音環","Harmonic Ring"}},
    SignatureEntry{4,{"浮沈列","Bobbing Line"}},
    SignatureEntry{4,{"測深錘","Sounding Lead"}},
    SignatureEntry{4,{"係留索","Mooring Lines"}},
    SignatureEntry{5,{"落蝋","Wax Drops"}},
    SignatureEntry{5,{"小印環","Signet Ring"}},
    SignatureEntry{5,{"灯芯","Candlewick"}},
    SignatureEntry{1,{"通票交換","Token Exchange"}},
    SignatureEntry{2,{"風切羽の影","Feather Shadow"}},
    SignatureEntry{3,{"無音搬送波","Silent Carrier"}},
    SignatureEntry{4,{"閘室注排水","Lock Cycle"}},
    SignatureEntry{5,{"複写封緘","Counterseal"}},
    SignatureEntry{6,{"照準糸","Crosshairs"}},
    SignatureEntry{6,{"二点視差","Parallax"}},
    SignatureEntry{6,{"子午儀通過","Meridian Transit"}},
    SignatureEntry{6,{"分光稜鏡","Spectrum Prism"}},
    SignatureEntry{6,{"欠け星の目録","Missing Stars"}},
    SignatureEntry{6,{"零時子午線","Prime Meridian"}},
    SignatureEntry{6,{"食変光星","Eclipsing Binary"}},
    SignatureEntry{6,{"掩蔽の瞳","Occultation"}},
    SignatureEntry{6,{"太陽風境界","Heliopause"}},
    SignatureEntry{6,{"秤動の庭","Libration Garden"}},
    SignatureEntry{6,{"遠日点反転","Aphelion Turn"}},
    SignatureEntry{6,{"極軸歳差","Axial Precession"}},
    SignatureEntry{6,{"三天体会合","Triple Alignment"}},
    SignatureEntry{6,{"サロスの回廊","Saros Passage"}},
    SignatureEntry{6,{"暁光第一接触","First Light"}}
};
static_assert(signatureEntries.size() == static_cast<unsigned>(BossSignature::FirstLight) + 1);

// One name follows a bar from the cockpit through the seal result and into training.
inline constexpr std::array<std::array<Phrase,8>,5> guardianArtNames{{
    {Phrase{"終電遮断","Last Train Block"}, Phrase{"閉塞腕","Signal Arm"},
     Phrase{"転轍交差","Switchback"}},
    {Phrase{"架線渡り","Wire Walker"}, Phrase{"双翼鋏返し","Scissor Wings"},
     Phrase{"黒翼横滑り","Raven Slip"}},
    {Phrase{"三局呼応","Three Relays"}, Phrase{"交差搬送波","Crossed Waves"},
     Phrase{"折返し走査","Return Scan"}, Phrase{"位相転調","Phase Shift"}},
    {Phrase{"逆潮水門","Floodgate"}, Phrase{"返しの水撃","Water Hammer"},
     Phrase{"渦芯放流","Vortex Release"}, Phrase{"逆圧吸管","Siphon"},
     Phrase{"段波越流","Tidal Bore"}},
    {Phrase{"交差印章","Crossed Seal"}, Phrase{"薔薇窓","Rose Window"},
     Phrase{"余白転写","Margin Print"}, Phrase{"折丁の翼","Folded Wings"},
     Phrase{"振り香炉","Swinging Censer"}, Phrase{"天窓の瞳","Eye of the Vault"},
     Phrase{"朱線校閲","Redline Review"}, Phrase{"最後の署名","Last Signature"}}
}};
inline constexpr std::string_view phaseTitle(int sector,int phase,bool midboss=false,
                                             Language lang=Language::Japanese) {
    if(sector==6) return signatureEntries[static_cast<unsigned>(encounterTechnique(sector,phase,0,midboss))].title.in(lang);
    if(sector<1 || sector>static_cast<int>(guardianArtNames.size()) || phase<1)
        return {};
    if(midboss) {
        const auto movement=midbossTechnique(sector,phase);
        return signatureEntries[static_cast<unsigned>(movement)].title.in(lang);
    }
    return phase<=bossFor(sector).phases ? guardianArtNames[sector-1][phase-1].in(lang) : std::string_view{};
}

inline constexpr std::string_view techniqueName(BossSignature kind,int beats,Language lang=Language::Japanese) {
    if (kind == BossSignature::Crossing && beats == 1) return Phrase{"単線遮断","Single Barrier"}.in(lang);
    if (kind == BossSignature::WingDive && beats == 1) return Phrase{"片翼降下","One-Wing Dive"}.in(lang);
    const auto id = static_cast<unsigned>(kind);
    return id < signatureEntries.size() ? signatureEntries[id].title.in(lang) : std::string_view{};
}

inline constexpr std::string_view techniquePart(BossSignature kind,int phase,int beats,bool reprise,
                                                Language lang=Language::Japanese) {
    using enum BossSignature;
    switch(kind) {
    case Crossing: return beats==1 ? Phrase{"単線","Single Track"}.in(lang) : Phrase{"複線","Double Track"}.in(lang);
    case Doppler: return Phrase{"偏移周波","Doppler Shift"}.in(lang);
    case PhaseKey: return Phrase{"位相階段","Phase Steps"}.in(lang);
    case Spillway: return Phrase{"弁放水","Valve Release"}.in(lang);
    case ValveWake: return Phrase{"返し波","Backwash"}.in(lang);
    case RelayEcho: return phase==1 ?
        (reprise ? Phrase{"応答","Answer"}.in(lang) : Phrase{"呼出","Call"}.in(lang)) : std::string_view{};
    case Counterflow: return phase==1 ?
        (reprise ? Phrase{"反転","Reverse"}.in(lang) : Phrase{"放水","Flow"}.in(lang)) : std::string_view{};
    case Seal: return phase==1 ?
        (reprise ? Phrase{"追印","Countersign"}.in(lang) : Phrase{"押印","Stamp"}.in(lang)) : std::string_view{};
    default: return {};
    }
}

} // namespace neon
