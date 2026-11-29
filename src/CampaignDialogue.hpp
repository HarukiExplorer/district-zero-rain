#pragma once

#include "StoryState.hpp"
#include "Pilots.hpp"

#include <span>
#include <string_view>

namespace neon {

enum class Speaker { Nagi, Ritsu, Iori, Sentinel, Kohaku, Shion };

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
    case Speaker::Kohaku:   return pilotInfo(Pilot::Kohaku).name;
    case Speaker::Shion:    return pilotInfo(Pilot::Shion).name;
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
// After the Sentinel falls. The tide gate keeps its power and Sakaki can let go of the lever.
inline constexpr DialogueLine epilogue[] {
    {Iori, "聖堂の応答が消えた。潮門の送電、手動側に戻ってる。……榊さん、聞こえますか。"},
    {Nagi, "もうレバーから手を離していいよ、榊さん。ここを無人だなんて、誰にも言わせない。"},
    {Ritsu, "検問の記録は私が書き直す。零番街の在留者は零じゃない。全員の名前を書く。"},
    {Nagi, "七両目の名簿もお願い。甲斐が乗せた人たちの名前、ちゃんと残して。"},
    {Iori, "雨が上がる。高架の向こうが明るい。凪、帰りの航路は空けておいた。"},
    {Nagi, "うん。帰りに、あの音を聞くって約束したから。"},
};

inline constexpr DialogueLine epilogueRollCall[] {
    {Iori, "聖堂の応答が消えた。潮門の電流計は生きてる。呼びかけてるんだが……。"},
    {Nagi, "変電所には私が降りる。伊織さん、駅についたら鉛筆を一本、甲斐さんに貸して。"},
    {Ritsu, "乗車簿も持っていく。今度は窓口で、一人ずつ聞くよ。"},
};
inline constexpr DialogueLine epilogueVoices[] {
    {Iori, "凪、録音の最後、もう一度だけ聞かせてくれないか。"},
    {Nagi, "帰ったら本人に聞いて。律、変電所への道、一緒に来てくれる？"},
    {Ritsu, "行く。七両分、名前を書き終えたらね。榊さんの欄は空けておく。"},
};
inline constexpr DialogueLine epilogueGate[] {
    {Iori, "潮門の電流計が戻った。凪、回線はそのままにしてくれ。"},
    {Nagi, "……二回。大丈夫、聞こえてる。今そっちに降りるよ。"},
    {Ritsu, "検問を開けた。あの人が息をつけるうちに迎えに行って。"},
};

// One line per Sentinel phase (entry, second, third), then one as it breaks apart.
inline constexpr DialogueLine bossLines[] {
    {Sentinel, "迎撃機を確認。避難完了区域への侵入を排除する。"},
    {Sentinel, "在留者、零。在留者、零。……送電回線に、未登録の打音を検出。"},
    {Nagi, "聞こえるでしょう。あれが、ここにいる人の返事だよ。"},
    {Sentinel, "……在留者、一。潮門への送電を、継続——"},
};

inline constexpr DialogueLine bossWithoutGate[] {
    bossLines[0],
    {Sentinel, "潮門を切り離します。手動回路の応答を待っています。"},
    {Nagi, "私が降りて、扉を開ける。それまで電気を切らないで。"},
    {Sentinel, "……照合を中断。潮門への送電を、継続——"},
};
} // namespace dialogue

inline constexpr int EpilogueScene = 6;

inline constexpr std::span<const DialogueLine> dialogueFor(int scene, StoryState story = {}) {
    using namespace dialogue;
    switch (scene) {
    case 1: return oldQuarter;
    case 2: return viaduct;
    case 3: return story.carriageVoice ? std::span{relayVoices} : std::span{relayDistrict};
    case 4: return story.carriageVoice ? std::span{tideworksVoices} : std::span{tideworks};
    case 5:
        if (story.carriageVoice && story.gateLink) return cathedralBoth;
        if (story.carriageVoice) return cathedralVoices;
        if (story.gateLink) return cathedralGate;
        return cathedral;
    case EpilogueScene:
        if (story.carriageVoice && story.gateLink) return epilogue;
        if (story.carriageVoice) return epilogueVoices;
        if (story.gateLink) return epilogueGate;
        return epilogueRollCall;
    default: return {};
    }
}

// With a relief pilot at the controls, Nagi keeps the navigation and rescue channel.
inline constexpr DialogueLine pilotDialogueLine(int scene, StoryState story, Pilot pilot, int index) {
    const auto original = dialogueFor(scene, story)[index];
    if (pilot == Pilot::Nagi) return original;
    if (scene == 1 && index == 1) {
        if (pilot == Pilot::Kohaku) return {Speaker::Kohaku, "凪、後ろの席から高架を見て。律さん、あれは出発の汽笛だよ。昔は私も、あの音で配達に出た。"};
        return {Speaker::Shion, "凪、後席の受信機をこっちへ。……いまの汽笛、二度目だけ少し長い。録音じゃない。人が鳴らしてる。"};
    }
    if (scene == 2 && index == 1) {
        if (pilot == Pilot::Kohaku) return {Speaker::Kohaku, "この高架は足で覚えてる。電気が落ちても私が先を照らす。凪、車内放送を拾って。"};
        return {Speaker::Shion, "車内放送のスイッチが入った。後ろの車両から。凪、この周波数を空けておいて。"};
    }
    if (scene == 3 && index == 3) {
        if (pilot == Pilot::Kohaku) return {Speaker::Kohaku, "検問が開いた。律さん、次は変電所よ。私の配達帳には、あそこで荷物を受け取る人の名前がある。"};
        return {Speaker::Shion, "変電所の回線にも人の息が乗ってる。律さん、そこはまだ名簿を閉じないで。"};
    }
    return original;
}

// Text appears one character at a time. A press while it is still appearing shows the whole line.
inline constexpr float DialogueCharacterSeconds = 0.035f;

inline constexpr int characterCount(std::string_view text) {
    int count = 0;
    for (const char byte : text) count += (static_cast<unsigned char>(byte) & 0xC0) != 0x80;
    return count;
}

inline constexpr float revealSeconds(std::string_view text) {
    return characterCount(text) * DialogueCharacterSeconds;
}

inline constexpr DialogueLine bossLineFor(int index, StoryState story, Pilot pilot = Pilot::Nagi) {
    if (index == 2 && pilot == Pilot::Kohaku)
        return {Speaker::Kohaku, "榊さんの帰り道は私が開ける。凪、着陸まで呼び続けて。"};
    if (index == 2 && pilot == Pilot::Shion)
        return {Speaker::Shion, "この回線は切らせない。凪、呼んで。あなたの声なら届く。"};
    return story.gateLink ? dialogue::bossLines[index] : dialogue::bossWithoutGate[index];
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
