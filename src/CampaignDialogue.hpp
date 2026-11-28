#pragma once

#include "StoryState.hpp"

#include <span>
#include <string_view>

namespace neon {

enum class Speaker { Nagi, Ritsu, Iori, Sentinel };

struct DialogueLine {
    Speaker speaker;
    std::string_view text;
};

inline constexpr std::string_view speakerName(Speaker speaker) {
    switch (speaker) {
    case Speaker::Nagi:     return "凪";
    case Speaker::Ritsu:    return "警備隊長・律";
    case Speaker::Iori:     return "防衛管制官・伊織";
    case Speaker::Sentinel: return "センチネル";
    }
    return {};
}

namespace dialogue {
using enum Speaker;

inline constexpr DialogueLine oldQuarter[] {
    {Ritsu, "凪、戻れ。避難完了の欄に署名したのは私だ。もう迎えに行く人間はいない。"},
    {Nagi, "じゃあ、この音は何？　運転士がさっきから汽笛を鳴らしてる。"},
    {Ritsu, "……七両目。昨日、私が空欄のまま通した車両だ。検問機はもう止められない。"},
    {Nagi, "だったら踏切だけ下ろして。あの人たち、まだ帰る途中だよ。"},
};
inline constexpr DialogueLine viaduct[] {
    {Iori, "高架の電気を切る。潮門と列車を、一本の線じゃ支えきれない。"},
    {Nagi, "甲斐さん、電池で行けるって。待って。誰かが車内放送のマイクを握ってる。"},
    {Iori, "最後尾の発信灯だ。そばをゆっくり飛べば、声を機体に録れる。"},
    {Nagi, "どうして知ってるの。……ううん、先に列車を渡そう。"},
};
inline constexpr DialogueLine relayDistrict[] {
    {Ritsu, "七両目の録音は空か。聖堂の名簿には、私の署名しか残ってない。"},
    {Nagi, "だったら私が証人になる。すぐ横を飛んだ。窓が人の息で曇ってた。"},
    {Ritsu, "……検問を開ける。空欄にあんたの名前は書かない。訂正するのも私の仕事だ。"},
    {Nagi, "律、変電所にも人がいる。そこだけは空欄にしないで。"},
};
inline constexpr DialogueLine relayVoices[] {
    {Ritsu, "録音をもう一度。後ろで小さい声がする。『お母さん、次は私？』って。"},
    {Nagi, "マイクを順番に回してる。一人ずつ、自分の名前を言ってるんだ。"},
    {Ritsu, "私が消した一行に、こんなに……。凪、検問を開ける。録音は私にも預けて。"},
    {Nagi, "最後の人まで聞いてね。私は変電所に向かう。"},
};
inline constexpr DialogueLine tideworks[] {
    {Iori, "榊さんは、手で潮門を閉めてる。列車が抜けたら聖堂は街を無人と見なす。電気が落ちるぞ。"},
    {Nagi, "あの人を呼んで。自分の声で、まだここにいるって言ってもらう。"},
    {Iori, "両手が離せない。返事なら、いつもレバーを二度叩く。点検灯に寄れば回線がつながる。"},
    {Nagi, "そんな小さな音も、知ってる人には言葉なんだね。"},
};
inline constexpr DialogueLine tideworksVoices[] {
    {Iori, "七両目の最後の声、俺の娘だ。朝、仕事へ出るときはまだ寝てた。"},
    {Nagi, "伊織さん、帰ったら続きを聞いてあげて。今は変電所につないで。"},
    {Iori, "榊さんが手動で門を閉めてる。両手が離せないときは、レバーを二度叩く人だ。"},
    {Nagi, "点検灯が生きてるうちに寄ってみる。列車の次は、あの人の番。"},
};
inline constexpr DialogueLine cathedral[] {
    {Sentinel, "最終列車、通過。零番街の在留者、零。潮門への送電を終了する。"},
    {Nagi, "待って。運転席に甲斐さんがいた。変電所には榊さんがいる。"},
    {Sentinel, "照合できる記録がありません。迎撃を開始します。"},
    {Nagi, "じゃあ私の名前は残して。凪。これから変電所へ迎えに行く。"},
};
inline constexpr DialogueLine cathedralVoices[] {
    {Sentinel, "最終列車、通過。零番街の在留者、零。"},
    {Nagi, "七両目の録音を送る。この人たちが帰る街を、まだ閉じないで。"},
    {Sentinel, "乗客の記録を受理。変電所内の生存信号は確認できません。迎撃に移ります。"},
    {Nagi, "返事がないなら、会いに行く。律、その録音をなくさないで。"},
};
inline constexpr DialogueLine cathedralGate[] {
    {Sentinel, "最終列車、通過。変電所から未登録の機械音を検出。回線を閉じます。"},
    {Nagi, "榊さん、もう一度。……ほら、二回。私の呼びかけに答えてる。"},
    {Sentinel, "作業者番号がありません。迎撃機は退避せよ。"},
    {Nagi, "榊さん、迎えに行く。今度は私がそっちの扉を二度叩くから。"},
};
inline constexpr DialogueLine cathedralBoth[] {
    {Sentinel, "最終列車、通過。残留者の申告はありますか。"},
    {Nagi, "七両目のみんな、マイクを変電所へ。一緒に榊さんを呼んで。"},
    {Sentinel, "乗客の呼びかけに、変電所から二度の応答。照合中。迎撃命令は解除できません。"},
    {Nagi, "律、送電をつなぎ直して。榊さんが手を離すまで、迎撃機は私が引き受ける。"},
    {Sentinel, "訂正を受理。零番街の在留者、一名。"},
};
} // namespace dialogue

inline constexpr std::span<const DialogueLine> dialogueFor(int sector, StoryState story = {}) {
    using namespace dialogue;
    switch (sector) {
    case 1: return oldQuarter;
    case 2: return viaduct;
    case 3: return story.carriageVoice ? std::span{relayVoices} : std::span{relayDistrict};
    case 4: return story.carriageVoice ? std::span{tideworksVoices} : std::span{tideworks};
    case 5:
        if (story.carriageVoice && story.gateLink) return cathedralBoth;
        if (story.carriageVoice) return cathedralVoices;
        if (story.gateLink) return cathedralGate;
        return cathedral;
    default: return {};
    }
}

inline constexpr Speaker opponentFor(int sector) {
    const auto scene = dialogueFor(sector);
    return scene.empty() ? Speaker::Sentinel : scene.front().speaker;
}

struct StoryEnding {
    std::string_view title, first, second;
};

inline constexpr StoryEnding endingFor(StoryState story) {
    switch (story.ending()) {
    case Ending::FirstTrain:
        return {"折り返しの始発", "夜明け、最終列車が榊を迎えに戻った。七両目の扉が開く。", "「お疲れさま」。返事の代わりに、榊は手すりを二度叩いた。"};
    case Ending::Voices:
        return {"七両目の声", "律は最後の名前まで聞き取り、避難記録を書き直した。", "余白に「榊、迎えに行く」と書き、凪と二人で駅を出た。"};
    case Ending::Knocks:
        return {"二度のノック", "凪が変電所の扉を二度叩くと、内側からも二度、音がした。", "榊は油のついた手を差し出す。「七両目、みんな乗れたかい」"};
    case Ending::RollCall:
        return {"朝の点呼", "堤防の駅で甲斐は白紙の乗車簿を開き、一人ずつ名前を聞いた。", "凪は変電所の前に機体を降ろす。朝の雨の中、返事を待つ。"};
    }
    return {};
}

} // namespace neon
