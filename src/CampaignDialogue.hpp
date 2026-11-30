#pragma once

#include "StoryState.hpp"
#include "Pilots.hpp"
#include "DistrictBosses.hpp"
#include "DistrictMidbosses.hpp"

#include <span>
#include <string_view>

namespace neon {

enum class Speaker { Nagi, Ritsu, Iori, Kohaku, Shion, Hasegawa, Tsubame, Saku, Tomoe, Haruna,
                     Anzu, Gen, Toko, Migiwa, Suzuri };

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

inline constexpr int midbossSpeakerSector(Speaker speaker) {
    switch (speaker) {
    case Speaker::Anzu:   return 1;
    case Speaker::Gen:    return 2;
    case Speaker::Toko:   return 3;
    case Speaker::Migiwa: return 4;
    case Speaker::Suzuri: return 5;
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
    case Speaker::Anzu:
    case Speaker::Gen:
    case Speaker::Toko:
    case Speaker::Migiwa:
    case Speaker::Suzuri:   return midbossFor(midbossSpeakerSector(speaker)).pilotName;
    }
    return {};
}

namespace dialogue {
using enum Speaker;

inline constexpr DialogueLine ticketBarrier[] {
    {Anzu, "『切符鋏』の杏、旧市街の集札係です。七両目の窓、見える？　子どもが切符を硝子に押しつけてる。"},
    {Nagi, "見えた。丸い穴が二つ。杏さんが切ったの？",
        "杏さん、その丸い穴、昔ここで配達員用の切符に開けてくれたね。二つなら帰りの分もある。",
        "杏さん、映像を止めて。穴が二つある。あの子、裏の行き先まで見せようとしてる。"},
    {Anzu, "朝、私が切った往復券だよ。なのに放送は避難完了。あの子はどこへ帰ればいいの。"},
    {Nagi, "踏切の長谷川さんに聞こう。切符が見えるところまで行きたい。"},
    {Anzu, "長谷川には私が知らせる。でも信号が赤いうちは、集札係はここを開けられない。私の鋏、抜けられる？"},
};
inline constexpr DialogueLine wireSurvey[] {
    {Gen, "架線検測機『綱渡り』の弦だ。そこで止まれ。吊り線が一本、後ろの車両の屋根に乗った。"},
    {Nagi, "弦さん、先頭の甲斐さんには見えない。こっちから尾灯まで見に行く。",
        "弦さん、その継ぎ目は知ってる。橋桁の外を回れば最後尾をのぞける。先に行かせて。",
        "弦さん、尾灯の回線を拾える距離に寄りたい。最後尾が渡り切ったら、私が知らせる。"},
    {Gen, "燕が橋の向こうで電気を落とす。俺が吊り線を引いてるうちに、屋根から離してくれ。"},
    {Nagi, "線の先は見えた。そっちの巻き取り腕を外すよ。"},
    {Gen, "やってくれ。巻き取り腕を守る放電が両翼から飛ぶ。俺は橋脚に降りて燕を呼ぶ。"},
};
inline constexpr DialogueLine tuningRoom[] {
    {Toko, "『音叉』の透子です。聞いて、これが塔から戻った音。七両目のところだけ、綺麗に一秒抜けてる。"},
    {Nagi, "透子さん、窓の中に人を見た。その一秒に何が書かれるの？",
        "透子さん、そこに零って書かれたら、私が届けた荷物も受け取った人も消えちゃうよ。",
        "透子さん、雨音まで同時に消えた。車内の無音じゃない。塔のどこで切れたの？"},
    {Toko, "受信できないと、塔は乗客ゼロと打つの。昔その設定を書いたのは私。朔はまだ、それを読み上げてる。"},
    {Nagi, "朔に会う。何も届かなかったって、そのまま書いてもらおう。"},
    {Toko, "翼の間が記録筒よ。そこは残して。両側の送信器を落とせば、あの一秒は上書きされずに済む。"},
};
inline constexpr DialogueLine tuningVoices[] {
    tuningRoom[0],
    {Nagi, "透子さん、私の受信機には声が残ってる。いま送る。同じ一秒に重ねてみて。",
        "透子さん、私の知ってる人の声だよ。荷物を渡す時の、あの『どうも』が入ってる。",
        "透子さん、片耳に塔、もう片方に私の録音を。その一秒、こっちには人の息が入ってる。"},
    tuningRoom[2], tuningRoom[3], tuningRoom[4],
};
inline constexpr DialogueLine buoyWatch[] {
    {Migiwa, "救助機『浮標』の汀。水面の黄色い灯、踏まないで。あの下に病棟の酸素管が通ってる。"},
    {Nagi, "汀さん、変電所の扉まで行ける？　榊さんを呼びに来た。",
        "汀さん、榊さんに配達したときは西の階段を使った。あそこは、まだ水から出てる？",
        "汀さん、変電所の呼出音がポンプに埋もれる。水の上に顔を出せる場所を教えて。"},
    {Migiwa, "西の階段は水の下。病棟の弁を閉めたまま、変電所だけを抜ける古い水路が一本ある。"},
    {Nagi, "取水口にいる巴に伝える。その水路を手動で開けば、両方残せるね。"},
    {Migiwa, "水路の図は送った。酸素管を巻いた網は機体ごと持ち上げる。私が引いた瞬間、留め金を撃って。"},
};
inline constexpr DialogueLine waxArchive[] {
    {Suzuri, "原簿の番をしている硯だ。私の機が『封蝋』。その先へ運ぶものを、一つだけ言ってくれ。"},
    {Nagi, "七両目の子の往復券。丸い穴が二つあった。帰ってくる分を消させたくない。",
        "七両目の子の往復券。杏さんの鋏の跡を見た。今度は帰る方の切符を使わせてあげたい。",
        "七両目を空欄にした記録。受信できなかった一秒に、塔が勝手に零と打った。その訂正を。"},
    {Suzuri, "昔ここで息子に帰りの切符を買った。行き先だけが原簿に残った。帰りの欄は、今も開けてある。"},
    {Nagi, "今夜の欄も開けておいて。変電所には榊さんがいる。自分の名前は自分で書ける。"},
    {Suzuri, "原簿の下に白紙を一枚挟んだ。封を切れば護衛砲が撃つ。私が機首を外に振る間に、榛名のところへ。"},
};
inline constexpr DialogueLine waxVoices[] {
    waxArchive[0],
    {Nagi, "七両目の録音。あの子が大きく息を吸って、自分の名前を言うところまで。",
        "七両目の録音。荷物を届けた家の人が何人もいるよ。この声を聖堂まで配達したい。",
        "七両目の録音。原音は私が持つ。写しを預かって。もし回線が切れたら、続きはあなたが聞かせて。"},
    waxArchive[2], waxArchive[3], waxArchive[4],
};
inline constexpr DialogueLine waxGate[] {
    waxArchive[0],
    {Nagi, "扉を叩く音。榊さんを呼ぶと、必ず二度返ってくる。そっちでも聞いて。",
        "扉を二度叩く音。私が配達に行くと、榊さんは伝票に判を押す前に、いつもそうした。",
        "潮門の呼びかけと返事を一組。私の声、その後ろに二回。切れ目を詰めず、そのまま聞いて。"},
    waxArchive[2], waxArchive[3], waxArchive[4],
};
inline constexpr DialogueLine waxBoth[] {
    waxArchive[0],
    {Nagi, "七両目から変電所に呼びかけた記録を作りたい。人が人を呼ぶところを、一枚の紙に残したい。",
        "今夜の帰りの切符。七両目の人たちが榊さんを呼べば、あの人の分も帰りの席が要るよ。",
        "二本の回線を一本に。七両目の声で榊さんを呼んで、あの二度の返事まで一緒に残したい。"},
    waxArchive[2], waxArchive[3], waxArchive[4],
};

inline constexpr DialogueLine oldQuarter[] {
    {Hasegawa, "『番犬』の長谷川だ。杏から往復券のことは聞いた。踏切に小さい靴が片方ある。人影は見えるか。"},
    {Nagi, "長谷川さん、踏切は空いたよ。あとは遮断機だけ。ほら、運転士が汽笛を鳴らしてる。",
         "長谷川さん、その踏切、配達のたびに渡ったよ。人はみんな駅側にいる。ほら、出発の汽笛だ。",
         "長谷川さん、人影は駅側。踏切にはいない。今の汽笛、聞こえた？　二度目だけ長い。人が鳴らしてる。"},
    {Ritsu, "雨で名簿が読めなかった。空欄でも列車だけは出したくて、昨日、私が署名した。あの七両目に。"},
    {Hasegawa, "隊長、俺に見える信号はまだ赤だ。あの子が靴を拾いに戻ってきたら、どうする。"},
    {Nagi, "靴は帰りに私が拾う。律、列車に青を。長谷川さん、線路から離れよう。"},
    {Hasegawa, "……いいだろう。番犬を線路の外に出す。そこから先は俺が相手だ。踏切には一発も落とすなよ。"},
};
inline constexpr DialogueLine viaduct[] {
    {Tsubame, "『渡り鴉』の燕。弦は橋脚に降りた。下には班員があと三人。次に架線が焼ければ、その上に落ちる。"},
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
    {Saku, "中継機『反響』の朔です。透子さんが残した一秒、聞きました。僕の送信欄にはもう『零』が入ってる。"},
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
    {Tomoe, "排水口の上だ。『逆潮』の巴。汀の網は上がった。だが、古い水路を開けられるのは聖堂の手動盤だけだ。"},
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
    {Haruna, "『センチネル』の榛名です。硯の白紙が届いた。ここに誰の名も書けなければ、夜明けに潮門の電気は落ちます。"},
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
    {Ritsu, "硯さんの白紙を広げた。今度は乗った人が自分で名前を書く。私の署名は、その下に置くよ。"},
    {Nagi, "七両目の名簿もお願い。甲斐が乗せた人たちの名前、ちゃんと残して。"},
    {Iori, "雨が上がる。高架の向こうが明るい。凪、帰りの航路は空けておいた。"},
    {Nagi, "うん。帰りに、あの音を聞くって約束したから。"},
};

inline constexpr DialogueLine epilogueRollCall[] {
    {Iori, "聖堂の応答が消えた。潮門の電流計は生きてる。呼びかけてるんだが……。"},
    {Nagi, "変電所には私が降りる。伊織さん、駅についたら鉛筆を一本、甲斐さんに貸して。"},
    {Ritsu, "杏も窓口に来てる。硯さんの白紙を渡してくる。今度は一人ずつ、自分の手で書けるように。"},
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
inline constexpr int midbossScene(int sector) { return EpilogueScene + sector; }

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
    case midbossScene(1): return ticketBarrier;
    case midbossScene(2): return wireSurvey;
    case midbossScene(3): return story.carriageVoice ? std::span{tuningVoices} : std::span{tuningRoom};
    case midbossScene(4): return buoyWatch;
    case midbossScene(5):
        if (story.gateLink) return story.carriageVoice ? std::span{waxBoth} : std::span{waxGate};
        return story.carriageVoice ? std::span{waxVoices} : std::span{waxArchive};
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
