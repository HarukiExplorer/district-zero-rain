#pragma once

#include "StoryState.hpp"
#include "Pilots.hpp"
#include "DistrictBosses.hpp"

#include <span>
#include <string_view>

namespace neon {

enum class Speaker { Nagi, Ritsu, Iori, Kohaku, Shion, Hasegawa, Tsubame, Saku, Tomoe, Haruna };

struct DialogueLine {
    Speaker speaker;
    std::string_view text;
    // Lines from the pilot at the controls can have a reply for each relief pilot.
    std::string_view kohaku{}, shion{};
};

inline constexpr int bossSpeakerSector(Speaker speaker) {
    switch (speaker) {
    case Speaker::Hasegawa: return 1;
    case Speaker::Tsubame: return 2;
    case Speaker::Saku: return 3;
    case Speaker::Tomoe: return 4;
    case Speaker::Haruna: return 5;
    default: return 0;
    }
}

inline constexpr std::string_view speakerName(Speaker speaker) {
    switch (speaker) {
    case Speaker::Nagi:     return "凪";
    case Speaker::Ritsu:    return "警備隊長・律";
    case Speaker::Iori:     return "防衛管制官・伊織";
    case Speaker::Kohaku:   return pilotInfo(Pilot::Kohaku).name;
    case Speaker::Shion:    return pilotInfo(Pilot::Shion).name;
    case Speaker::Hasegawa:
    case Speaker::Tsubame:
    case Speaker::Saku:
    case Speaker::Tomoe:
    case Speaker::Haruna:   return bossFor(bossSpeakerSector(speaker)).pilotName;
    }
    return {};
}

namespace dialogue {
using enum Speaker;

inline constexpr DialogueLine oldQuarter[] {
    {Hasegawa, "正面の機へ。踏切の上にいる『番犬』の長谷川だ。小さい靴が片方落ちてる。そっちから人影は見えるか。"},
    {Nagi, "長谷川さん、踏切は空いたよ。あとは遮断機だけ。ほら、運転士が汽笛を鳴らしてる。",
         "長谷川さん、その踏切、配達のたびに渡ったよ。人はみんな駅側にいる。ほら、出発の汽笛だ。",
         "長谷川さん、人影は駅側。踏切にはいない。今の汽笛、聞こえた？　二度目だけ長い。人が鳴らしてる。"},
    {Ritsu, "七両目だ。昨日、私が乗車簿を空欄のまま通した。長谷川、その車両にも人がいる。"},
    {Hasegawa, "隊長、俺に見える信号はまだ赤だ。あの子が靴を拾いに戻ってきたら、どうする。"},
    {Nagi, "靴は帰りに私が拾う。律、列車に青を。長谷川さん、線路から離れよう。"},
    {Hasegawa, "……いいだろう。番犬を線路の外に出す。そこから先は俺が相手だ。踏切には一発も落とすなよ。"},
};
inline constexpr DialogueLine viaduct[] {
    {Tsubame, "『渡り鴉』の燕。あんたから見て左、架線に爪を掛けたのが私。橋の下にうちの班が三人いる。列車を止めて。"},
    {Nagi, "燕、爪を引かないで。最後尾の灯は消えたけど、まだ車輪の音がする。",
         "燕、昔の配達路を覚えてる。先頭を橋の外まで誘導するから、それまで架線を持たせて。",
         "燕、車内放送は切れたけど架線には電気が来てる。最後尾が通るまで爪をそのままにして。"},
    {Tsubame, "風防に焼けた碍子が当たってる。次に落ちたら、あの三人の上だよ。"},
    {Nagi, "最後尾の赤が分岐器を越えるまで待って。もうすぐよ。"},
    {Tsubame, "……最後尾が見えない。私は私の班を守る。渡り鴉の機首、そっちに向けるよ。"},
};
inline constexpr DialogueLine viaductVoices[] {
    viaduct[0],
    {Nagi, "燕、七両目から『聞こえますか』って。そっちにもつなぐよ。この列車、まだ人を乗せてる。",
         "燕、七両目の声、聞こえる？　昔の配達路を飛ぶから、あの人たちを橋の外まで送らせて。",
         "燕、七両目からの声を送る。録音じゃないよ。架線を外したら、この人たちは橋に取り残される。"},
    viaduct[2],
    {Iori, "……架線をあと一分だけ持たせる。その声、消さないでくれ。"},
    viaduct[4],
};
inline constexpr DialogueLine relayDistrict[] {
    {Saku, "中継機『反響』の朔です。左翼の下に列車が見えます。乗客はゼロ。僕は何を塔に送ればいいんですか。"},
    {Nagi, "朔、七両目の窓を見て。曇ってる。さっき私が横を飛んだとき、人が息を吹きかけてた。",
         "朔、配達帳なら私の膝にある。あの列車で荷物を受け取った人の署名、日付もちゃんと残ってる。",
         "朔、七両目の窓は内側から曇ってる。録音が取れなかっただけ。ゼロって送らないで。"},
    {Ritsu, "聖堂の名簿にあるのは私の署名だ。検問を開ける。あの空欄は私が訂正する。"},
    {Saku, "空の乗車簿は僕の機体から自動で送られます。送信を切れば救難用の灯まで消える。"},
    {Nagi, "灯は残そう。あなたの翼から中継器だけ外す。朔、回線を開けて。"},
    {Saku, "回線は開けておきます。けど、翼を明け渡すわけにはいかない。……『反響』、旋回します。"},
};
inline constexpr DialogueLine relayVoices[] {
    relayDistrict[0],
    {Nagi, "朔、七両目の録音を送る。マイクを順番に回して、一人ずつ名乗ってる。最後の子まで聞いて。",
         "朔、配達で何度も聞いた声だよ。この人に荷物を渡したことがある。私の受領簿と照らして。",
         "朔、録音の後ろで『お母さん、次は私？』って。そこの音量だけ上げる。今度は聞き取れる？"},
    {Ritsu, "私が消した一行に、こんなに……。検問を開ける。その録音は私にも預けて。"},
    relayDistrict[3],
    {Nagi, "中継器だけを切り離す。朔、録音の最後の子の名前を、あなたの声で読んで。"},
    relayDistrict[5],
};
inline constexpr DialogueLine tideworks[] {
    {Tomoe, "排水口の上だ。『逆潮』の巴、そっちの機影を確認した。私の下へは入るな。もうポンプが回ってる。"},
    {Nagi, "巴、変電所はまだ空じゃない。レバーを握ってる榊さんが、あの扉から出てきてない。",
         "巴、あの扉は内側に開くんだ。配達で知ってる。今そこへ水を落としたら、榊さんに開けられない。",
         "巴、水音しか拾えない。榊さんが出てきたところを、操縦席から見た？　見てないなら待って。"},
    {Iori, "榊さん、返事を。……潮門の入口の灯はつけておきます。"},
    {Tomoe, "こっちの窓からは病棟が見える。一階はまだ明かりがついてる。ポンプを絞れば、あっちに水が入る。"},
    {Nagi, "病棟側は閉めたままにしよう。手動に切り替える間だけ、取水口の前を空けて。"},
    {Tomoe, "あの病室の窓より水が高いんだ。まだそこは空けられない。……『逆潮』、正面を向いた。来な。"},
};
inline constexpr DialogueLine tideworksVoices[] {
    tideworks[0], tideworks[1],
    {Iori, "七両目の最後の声、俺の娘だ。あの子が帰る街に榊さんもいてほしい。入口の灯はつけておく。"},
    tideworks[3], tideworks[4], tideworks[5],
};
inline constexpr DialogueLine tideworksGate[] {
    tideworks[0],
    {Nagi, "巴、いまの二回、聞こえた？　榊さんがレバーを叩いた。あなたの真下にいる。",
         "巴、レバーを二度叩く音、聞いて。配達に行くと榊さんはいつもそうやって扉を開けてくれた。",
         "巴、ポンプの音に二回だけ打音が入った。榊さんのいる側から。そっちの回線にも回す。"},
    tideworks[2], tideworks[3],
    {Nagi, "榊さん、聞こえたよ。手すりにつかまって。巴、手動に切り替える間だけ取水口を空けて。"},
    tideworks[5],
};
inline constexpr DialogueLine tideworksBoth[] {
    tideworks[0], tideworksGate[1], tideworksVoices[2], tideworks[3], tideworksGate[4], tideworks[5],
};
inline constexpr DialogueLine cathedral[] {
    {Haruna, "正面の機へ。『センチネル』の榛名です。私の操縦席に、潮門への送電を終える署名欄が出ています。"},
    {Nagi, "榛名さん、待って。運転席に甲斐さんがいた。変電所には榊さんがいる。",
         "榛名さん、私の配達帳には甲斐さんと榊さんの署名がある。あなたの名簿に二人はいる？",
         "榛名さん、応答なしと在留者ゼロは別の記録よ。署名前に、もう一度あの二人を呼ばせて。"},
    {Haruna, "私も二人を知っている。だからこそ、空耳で街一つの電気は戻せない。そこを退いて。"},
    {Nagi, "じゃあ私の名前を残して。凪。変電所へ二人を迎えに行く。"},
    {Haruna, "凪、記録したわ。聖堂へ降りるなら、この機を越えて。……照準を合わせます。"},
};
inline constexpr DialogueLine cathedralVoices[] {
    cathedral[0],
    {Nagi, "榛名さん、七両目の録音を送る。この人たちが帰る街を、まだ閉じないで。",
         "榛名さん、この声、私が荷物を渡した人だよ。七両目の録音を聞いて。帰りの荷物もまだ預かってる。",
         "榛名さん、七両目の録音を流す。小さい子が最後に自分の名前を言うから、そこまで聞いて。"},
    {Haruna, "確かに乗客の声ね。……変電所は静かなまま。あの扉を開けて、誰もいなかったらどうするの。"},
    {Nagi, "返事がないなら、会いに行く。律、その録音をなくさないで。"},
    {Haruna, "声は預かります。けれど、まだ着陸は許可できない。私の機首が見えるでしょう。そこまでよ。"},
};
inline constexpr DialogueLine cathedralGate[] {
    cathedral[0],
    {Nagi, "榛名さん、署名の前に聞いて。榊さん、もう一度。……ほら、二回。私の呼びかけに答えてる。",
         "榛名さん、二度鳴ったでしょう。昔、あの扉に配達に行くと、榊さんがいつもそうやって答えてくれた。",
         "榛名さん、回線を重ねるから聞いて。呼びかけるたびに二回。機械の周期音じゃない。"},
    {Haruna, "番号が載っていない。……昔、その音を壁越しに聞いたわ。もう一度、私にも聞かせて。"},
    {Nagi, "榊さん、迎えに行く。今度は私がそっちの扉を二度叩くから。"},
    {Haruna, "私もあの音を聞き届ける。手動回路に届くのはこの機の後ろよ。抜けられる？"},
};
inline constexpr DialogueLine cathedralBoth[] {
    cathedral[0],
    {Nagi, "榛名さん、回線を開けて。七両目のみんな、マイクを変電所へ。一緒に榊さんを呼んで。",
         "榛名さん、七両目につないで。みんな、榊さんの名前を呼ぼう。あの人なら、きっと二度叩いてくれる。",
         "榛名さん、七両目と変電所を同じ回線に入れる。呼んだ後は少し静かに。二度、音が返るから。"},
    {Haruna, "いま二回、返った。聞いたわ。送電を手動に戻す間、この機体は聖堂の迎撃回路につながったままよ。"},
    {Nagi, "律、送電をつなぎ直して。榊さんが手を離すまで、迎撃機は私が引き受ける。"},
    {Haruna, "在留者、一名。榛名の名で訂正します。迎撃が切れるまで機首を外に振る。私の翼の内側を抜けて。"},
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
    {Haruna, "私の機体を越えて。潮門までの最後の回路は、その先にある。"},
    {Haruna, "……また二回。操縦席の骨まで響く。あの扉を、誰かが叩いてる。"},
    {Nagi, "聞こえるでしょう。あれが、ここにいる人の返事だよ。"},
    {Haruna, "在留者、一。手動に切り替えた。榛名、これより脱出します。"},
};

inline constexpr DialogueLine bossWithoutGate[] {
    bossLines[0],
    {Haruna, "手動回路をつないだわ。潮門の向こうから返事は、まだ？"},
    {Nagi, "私が降りて、扉を開ける。それまで電気を切らないで。"},
    {Haruna, "照合はここまで。潮門の灯は残すわ。……脱出レバー、引きます。"},
};
} // namespace dialogue

inline constexpr int EpilogueScene = 6;

inline constexpr std::span<const DialogueLine> dialogueFor(int scene, StoryState story = {}) {
    using namespace dialogue;
    switch (scene) {
    case 1: return oldQuarter;
    case 2: return story.carriageVoice ? std::span{viaductVoices} : std::span{viaduct};
    case 3: return story.carriageVoice ? std::span{relayVoices} : std::span{relayDistrict};
    case 4:
        if (story.gateLink) return story.carriageVoice ? std::span{tideworksBoth} : std::span{tideworksGate};
        return story.carriageVoice ? std::span{tideworksVoices} : std::span{tideworks};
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
    if (pilot == Pilot::Kohaku && !original.kohaku.empty()) return {Speaker::Kohaku, original.kohaku};
    if (pilot == Pilot::Shion && !original.shion.empty()) return {Speaker::Shion, original.shion};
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
