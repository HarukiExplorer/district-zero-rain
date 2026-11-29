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
    {Ritsu, "凪、駅前の遮断機が下りた。『番犬』の長谷川は、私が封鎖を解くまで持ち場を離れない。"},
    {Nagi, "じゃあ、この音は何？　運転士がさっきから汽笛を鳴らしてる。"},
    {Hasegawa, "番犬から隊長。踏切にまだ小さい靴が片方ある。誰のだ。俺はここを開けていいのか。"},
    {Ritsu, "……七両目。昨日、私が空欄のまま通した車両だ。"},
    {Nagi, "長谷川さん、靴は任せた。律、列車に青を。番犬の正面は私が抜ける。"},
    {Hasegawa, "……隊長の署名はまだ赤だ。来るなら前から来い。踏切には一発も落とすなよ。"},
};
inline constexpr DialogueLine viaduct[] {
    {Iori, "分岐器の上に『渡り鴉』。燕が架線に回収爪を掛けた。飛び立てば、列車の電気が落ちる。"},
    {Nagi, "最後尾の灯は消えた。でも、まだ車輪の音がする。甲斐さん、そのまま走って。"},
    {Tsubame, "風防に焼けた碍子が降ってくる。橋の下にはうちの班が三人。私が線を引き受ける。離れて。"},
    {Nagi, "燕、最後尾の赤が分岐器を越えるまで待って。そこまで私が火の粉を引き受ける。"},
    {Tsubame, "だったら、あんたの翼を見せて。赤い灯を見失ったら、私はこの爪を引くよ。"},
};
inline constexpr DialogueLine viaductVoices[] {
    viaduct[0],
    {Nagi, "七両目から『聞こえますか』って。聞こえるよ。切らずに、そのまま話して。"},
    viaduct[2],
    {Iori, "……架線をあと一分だけ持たせる。その声、消さないでくれ。"},
    viaduct[4],
};
inline constexpr DialogueLine relayDistrict[] {
    {Ritsu, "七両目の録音は空か。聖堂の名簿には、私の署名しか残ってない。"},
    {Nagi, "だったら私が証人になる。すぐ横を飛んだ。窓が人の息で曇ってた。"},
    {Ritsu, "……検問を開ける。空欄にあんたの名前は書かない。訂正するのも私の仕事だ。"},
    {Nagi, "塔の『反響』が空の乗車簿を送り続けてる。あの送信を止める。"},
    {Saku, "反響の朔です。送信を切れば、救難用の灯まで落ちる。僕はこの操縦桿を渡せません。"},
    {Nagi, "灯は残そう。あなたの翼から中継器だけ外す。朔、最後まで回線を開けて。"},
};
inline constexpr DialogueLine relayVoices[] {
    {Ritsu, "録音をもう一度。後ろで小さい声がする。『お母さん、次は私？』って。"},
    {Nagi, "マイクを順番に回してる。一人ずつ、自分の名前を言ってるんだ。"},
    {Ritsu, "私が消した一行に、こんなに……。凪、検問を開ける。録音は私にも預けて。"},
    {Nagi, "最後の人まで聞いてね。塔の『反響』に、もう誰の声も上書きさせない。"},
    relayDistrict[4],
    {Nagi, "中継器だけを切り離す。朔、録音の最後の子の名前を、あなたの声で読んで。"},
};
inline constexpr DialogueLine tideworks[] {
    {Iori, "『逆潮』のポンプが回り始めた。榊さんはまだ、その真下でレバーを握ってる。"},
    {Nagi, "返事が聞こえない。伊織さん、入口の灯だけでも消さないで。"},
    {Tomoe, "逆潮の巴だ。水位はもう赤線を越えた。私がポンプを絞れば、低地の病室に水が入る。"},
    {Nagi, "まだ誰も扉から出てない。ポンプを止める。"},
};
inline constexpr DialogueLine tideworksVoices[] {
    {Iori, "七両目の最後の声、俺の娘だ。……『逆潮』が榊さんの真上で排水を始める。凪、頼む。"},
    tideworks[1], tideworks[2], tideworks[3],
};
inline constexpr DialogueLine tideworksGate[] {
    tideworks[0],
    {Nagi, "いま、レバーを二度叩いた。榊さんの手はまだそこにある。"},
    tideworks[2],
    {Nagi, "聞こえたよ、榊さん。手すりにつかまって。ポンプを止める。"},
};
inline constexpr DialogueLine tideworksBoth[] {
    tideworksVoices[0], tideworksGate[1], tideworks[2], tideworksGate[3],
};
inline constexpr DialogueLine cathedral[] {
    {Haruna, "センチネルの榛名です。空の乗車簿に最後の印を押すのは私。潮門の送電を終えます。"},
    {Nagi, "待って。運転席に甲斐さんがいた。変電所には榊さんがいる。"},
    {Haruna, "私もその二人を知っている。だからこそ、空耳で街一つの電気は戻せない。そこを退いて。"},
    {Nagi, "じゃあ私の名前は残して。凪。これから変電所へ迎えに行く。"},
};
inline constexpr DialogueLine cathedralVoices[] {
    cathedral[0],
    {Nagi, "七両目の録音を送る。この人たちが帰る街を、まだ閉じないで。"},
    {Haruna, "確かに乗客の声ね。……変電所は静かなまま。あの扉を開けて、誰もいなかったらどうするの。"},
    {Nagi, "返事がないなら、会いに行く。律、その録音をなくさないで。"},
};
inline constexpr DialogueLine cathedralGate[] {
    {Haruna, "センチネルの榛名です。変電所から打音がした。あれを人の返事として記録する根拠はある？"},
    {Nagi, "榊さん、もう一度。……ほら、二回。私の呼びかけに答えてる。"},
    {Haruna, "番号が載っていない。……昔、その音を壁越しに聞いたわ。もう一度、私にも聞かせて。"},
    {Nagi, "榊さん、迎えに行く。今度は私がそっちの扉を二度叩くから。"},
};
inline constexpr DialogueLine cathedralBoth[] {
    {Haruna, "センチネルの榛名です。私の手で閉じる前に、残っている人がいたら呼んで。回線は開けておく。"},
    {Nagi, "七両目のみんな、マイクを変電所へ。一緒に榊さんを呼んで。"},
    {Haruna, "いま二回、返った。聞いたわ。送電を手動に戻す間、この機体は聖堂の迎撃回路につながったままよ。"},
    {Nagi, "律、送電をつなぎ直して。榊さんが手を離すまで、迎撃機は私が引き受ける。"},
    {Haruna, "在留者、一名。榛名の名で訂正します。……凪、操縦桿を握って。"},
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
    if (pilot == Pilot::Nagi) return original;
    if (scene == 1 && index == 1) {
        if (pilot == Pilot::Kohaku) return {Speaker::Kohaku, "凪、後ろの席から高架を見て。律さん、あれは出発の汽笛だよ。昔は私も、あの音で配達に出た。"};
        return {Speaker::Shion, "凪、後席の受信機をこっちへ。……いまの汽笛、二度目だけ少し長い。録音じゃない。人が鳴らしてる。"};
    }
    if (scene == 2 && index == 1) {
        if (pilot == Pilot::Kohaku) return {Speaker::Kohaku, story.carriageVoice ?
            "七両目、聞こえるよ。昔の配達路を飛ぶから、うちの翼の灯についてきて。" :
            "最後尾は霧の中か。この高架は足で覚えてる。電気が落ちても私が先を照らす。"};
        return {Speaker::Shion, story.carriageVoice ?
            "七両目からの声、記録した。次は架線を守る。凪、その周波数を空けておいて。" :
            "車内放送は途切れたけど、架線にはまだ電気が来てる。凪、列車を見ていて。"};
    }
    if (scene == 3 && index == 3) {
        if (pilot == Pilot::Kohaku) return {Speaker::Kohaku, "『反響』を黙らせる。律さん、私の配達帳、まだ捨てないで。荷物を受け取った人の署名がある。"};
        return {Speaker::Shion, "『反響』の送信に、人の息が埋もれてる。律さん、少しだけ塔を黙らせる。耳を澄ませて。"};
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
