#pragma once

#include "StoryState.hpp"
#include "Pilots.hpp"
#include "DistrictBosses.hpp"
#include "DistrictMidbosses.hpp"

#include <span>
#include <optional>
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
    {Anzu, "長谷川には私から言う。信号が赤いうちは、この機の砲は止められない。鋏を開くよ。切れ目を抜けて。"},
};
inline constexpr DialogueLine wireSurvey[] {
    {Gen, "架線検測機『綱渡り』の弦だ。そこで止まれ。吊り線が一本、後ろの車両の屋根に乗った。"},
    {Nagi, "弦さん、先頭の甲斐さんには見えない。こっちから尾灯まで見に行く。",
        "弦さん、その継ぎ目は知ってる。橋桁の外を回れば最後尾をのぞける。先に行かせて。",
        "弦さん、尾灯の回線を拾える距離に寄りたい。最後尾が渡り切ったら、私が知らせる。"},
    {Gen, "燕が橋の向こうで電気を落とす。俺が吊り線を引いてるうちに、屋根から離してくれ。"},
    {Nagi, "線の先は見えた。そっちの巻き取り腕を外すよ。",
        "腕の継ぎ目が見えた。弦さん、巻き取りは私に任せて。凪、屋根の方を見てて。",
        "凪、車体の音を聞いてて。巻き取り腕は私が外す。"},
    {Gen, "切ってくれ。俺は橋脚に降りる。燕に伝えてくれ、屋根に線を落としたのは俺だ。班の連中に触らせるな。"},
};
inline constexpr DialogueLine wireVoices[] {
    wireSurvey[0],
    {Nagi, "弦さん、七両目から屋根を引っかく音がするって。私の回線で直接聞いて。",
        "弦さん、七両目に昔の届け先のおばちゃんがいる。天井を何かが擦ってるって。今つなぐよ。",
        "弦さん、車内のマイクをそっちに送る。音が左から右へ動いた。線が滑ってる。"},
    {Gen, "……聞こえた。巻き取ったら屋根が裂ける。燕に電気を落としてもらう。俺が線を持つ。"},
    wireSurvey[3],
    {Gen, "切ってくれ。俺は橋脚に降りて、その回線で七両目を聞く。屋根が静かになったら燕にも知らせる。"},
};
inline constexpr DialogueLine tuningRoom[] {
    {Toko, "『音叉』の透子です。橋を渡る音、六両までは塔から返ってきた。七両目のところだけ、一秒抜けてる。"},
    {Nagi, "透子さん、窓の中に人を見た。その一秒に何が書かれるの？",
        "透子さん、そこに零って書かれたら、私が届けた荷物も受け取った人も消えちゃうよ。",
        "透子さん、雨音まで同時に消えた。車内の無音じゃない。塔のどこで切れたの？"},
    {Toko, "音が途切れたら、塔は零と打つ。空の貨車を数えるために私がそう決めた。避難列車でも、同じ式のまま。"},
    {Nagi, "朔に会う。何も届かなかったって、そのまま書いてもらおう。"},
    {Toko, "翼の間が記録筒よ。そこは残して。両側の送信器を落とせば、あの一秒は上書きされずに済む。"},
};
inline constexpr DialogueLine tuningVoices[] {
    tuningRoom[0],
    {Nagi, "透子さん、私の受信機には声が残ってる。いま送る。同じ一秒に重ねてみて。",
        "透子さん、私の知ってる人の声だよ。荷物を渡す時の、あの『どうも』が入ってる。",
        "透子さん、片耳に塔、もう片方に私の録音を。その一秒、こっちには人の息が入ってる。"},
    tuningRoom[2],
    {Nagi, "二つとも朔に渡そう。どっちが塔の音か、透子さんの名前で印をつけて。"},
    {Toko, "印をつけた。この一秒は私が預かるわ。記録筒は翼の間よ。送信器を止めれば、朔に渡せる。"},
};
inline constexpr DialogueLine buoyWatch[] {
    {Migiwa, "救助機『浮標』の汀。朔の回線、ここまで届いてる。水面の黄色い灯が見える？　あの下は病棟の酸素管。"},
    {Nagi, "汀さん、変電所の扉まで行ける？　榊さんを呼びに来た。",
        "汀さん、榊さんに配達したときは西の階段を使った。あそこは、まだ水から出てる？",
        "汀さん、変電所の呼出音がポンプに埋もれる。水の上に顔を出せる場所を教えて。"},
    {Migiwa, "西の階段は水の下。病棟の弁を閉めたまま、変電所だけを抜ける古い水路が一本ある。"},
    {Nagi, "取水口にいる巴に伝える。その水路を手動で開けば、両方残せるね。"},
    {Migiwa, "水路の図は送った。酸素管を巻いた網は機体ごと持ち上げる。私が引いた瞬間、留め金を撃って。"},
};
inline constexpr DialogueLine buoyGate[] {
    buoyWatch[0],
    {Nagi, "汀さん、変電所を呼んだら二度返ってきた。榊さん、まだ下にいる。舟を寄せられる？",
        "汀さん、いまの二回は榊さんだよ。いつも荷物を渡してた西の階段、舟から見える？",
        "汀さん、私の呼びかけと、そのあとに返った二度の音を送る。あなたの艇から応答できる？"},
    {Migiwa, "届いた。西の階段は沈んだよ。古い水路を開けば変電所に舟がつけられる。病棟側の弁は閉めたままで。"},
    {Nagi, "榊さん、そこにいて。先に汀さんの舟を回す。"},
    {Migiwa, "救助艇を水路の出口へ回した。毛布も一枚、頼んである。酸素管の網を外したら、あんたは巴の取水口へ。"},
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
    waxArchive[2], waxArchive[3],
    {Suzuri, "録音の写しを原簿に挟んだ。榛名には白紙も回す。名前の字までは声じゃわからん。本人に書いてもらおう。"},
};
inline constexpr DialogueLine waxGate[] {
    waxArchive[0],
    {Nagi, "扉を叩く音。榊さんを呼ぶと、必ず二度返ってくる。そっちでも聞いて。",
        "扉を二度叩く音。私が配達に行くと、榊さんは伝票に判を押す前に、いつもそうした。",
        "潮門の呼びかけと返事を一組。私の声、その後ろに二回。切れ目を詰めず、そのまま聞いて。"},
    waxArchive[2], waxArchive[3],
    {Suzuri, "聞こえた。その扉の主に書いてもらう欄が要るな。白紙を榛名へ回す。迎えに行ったら、筆も渡してくれ。"},
};
inline constexpr DialogueLine waxBoth[] {
    waxArchive[0],
    {Nagi, "七両目から変電所に呼びかけた記録を作りたい。人が人を呼ぶところを、一枚の紙に残したい。",
        "今夜の帰りの切符。七両目の人たちが榊さんを呼べば、あの人の分も帰りの席が要るよ。",
        "二本の回線を一本に。七両目の声で榊さんを呼んで、あの二度の返事まで一緒に残したい。"},
    waxArchive[2], waxArchive[3],
    {Suzuri, "白紙を榛名へ回す。列車から変電所を呼ぶ間、綴じ紐は結ばずにおく。返事が来てから頁を閉じよう。"},
};

inline constexpr DialogueLine oldQuarter[] {
    {Hasegawa, "『番犬』の長谷川だ。杏から往復券のことは聞いた。踏切に小さい靴が片方ある。人影は見えるか。"},
    {Nagi, "長谷川さん、踏切は空いたよ。あとは遮断機だけ。ほら、運転士が汽笛を鳴らしてる。",
         "長谷川さん、その踏切、配達のたびに渡ったよ。人はみんな駅側にいる。ほら、出発の汽笛だ。",
         "長谷川さん、人影は駅側。踏切にはいない。今の汽笛、聞こえた？　二度目だけ長い。人が鳴らしてる。"},
    {Ritsu, "七両目は空欄だった。列車を出すために私が署名した。凪、そこから先の責任まで背負わなくていい。戻れ。"},
    {Hasegawa, "隊長、俺に見える信号はまだ赤だ。あの子が靴を拾いに戻ってきたら、どうする。"},
    {Nagi, "あの子を線路へ戻らせない。靴は帰りに私が届ける。律、列車に青を。"},
    {Hasegawa, "靴は俺が預かる。……『番犬』、線路脇へ。俺を越えたら高架まで列車につけ。踏切には一発も落とすなよ。"},
};
inline constexpr DialogueLine viaduct[] {
    {Tsubame, "『渡り鴉』の燕。弦は橋脚に降りた。下には班員があと三人。次に架線が焼ければ、その上に落ちる。"},
    {Nagi, "燕、爪を引かないで。最後尾の灯は消えたけど、まだ車輪の音がする。",
         "燕、昔の配達路を覚えてる。先頭を橋の外まで誘導するから、それまで架線を持たせて。",
         "燕、車内放送は切れたけど架線には電気が来てる。最後尾が通るまで爪をそのままにして。"},
    {Tsubame, "風防に焼けた碍子が当たってる。次に落ちたら、あの三人の上だよ。"},
    {Nagi, "最後尾の窓に並ぶ。私の翼が分岐器を越えるまで、あと少し待って。",
        "昔ここで荷を落として、下の班に拾ってもらった。あの人たちの頭上を越えたら、私が翼を振るよ。",
        "最後尾の車輪が継ぎ目を渡る音を拾う。聞こえたら、すぐにそっちへ送る。"},
    {Tsubame, "……最後尾が見えない。私は私の班を守る。渡り鴉の機首、そっちに向けるよ。"},
};
inline constexpr DialogueLine viaductVoices[] {
    viaduct[0],
    {Nagi, "燕、七両目から『聞こえますか』って。そっちにもつなぐよ。この列車、まだ人を乗せてる。",
         "燕、七両目の声、聞こえる？　昔の配達路を飛ぶから、あの人たちを橋の外まで送らせて。",
         "燕、七両目からの声を送る。録音じゃないよ。架線を外したら、この人たちは橋に取り残される。"},
    {Tsubame, "……声、聞こえた。弦、三人を橋脚の内側へ。最後尾が渡るまで、爪は私が支える。"},
    {Iori, "あと一分だけ送電を延ばす。燕、その声を上の塔にも回してくれ。"},
    {Tsubame, "塔につないだ。送電中は『渡り鴉』の迎撃も生きてる。私はこの爪を放さない。橋の向こうへ抜けて。"},
};
inline constexpr DialogueLine relayDistrict[] {
    {Saku, "中継機『反響』の朔です。透子さんが残した一秒、聞きました。僕の送信欄にはもう『零』が入ってる。"},
    {Nagi, "朔、七両目の窓を見て。曇ってる。さっき私が横を飛んだとき、人が息を吹きかけてた。",
         "朔、配達帳なら私の膝にある。あの列車で荷物を受け取った人の署名、日付もちゃんと残ってる。",
         "朔、七両目の窓は内側から曇ってる。録音が取れなかっただけ。ゼロって送らないで。"},
    {Ritsu, "聖堂の名簿にあるのは私の署名だ。検問を開ける。あの空欄は私が訂正する。"},
    {Saku, "空の乗車簿は僕の機体から自動で送られます。送信を切れば救難用の灯まで消える。"},
    {Nagi, "灯は残そう。あなたの翼から中継器だけ外す。朔、回線を開けて。",
        "あの灯は昔、夜の配達の目印だった。そこは避ける。朔、中継器がある方の翼を見せて。",
        "救難灯の音は私が聞いてる。朔、中継器だけ外すから、回線を開けておいて。"},
    {Saku, "救難灯は守ります。翼を外すなら、そのぶん僕が傾ける。灯を頼りに下って。潮門にはまだ当直がいます。"},
};
inline constexpr DialogueLine relayVoices[] {
    relayDistrict[0],
    {Nagi, "朔、七両目の録音を送る。マイクを順番に回して、一人ずつ名乗ってる。最後の子まで聞いて。",
         "朔、配達で何度も聞いた声だよ。この人に荷物を渡したことがある。私の受領簿と照らして。",
         "朔、録音の後ろで『お母さん、次は私？』って。そこの音量だけ上げる。今度は聞き取れる？"},
    {Ritsu, "あの空欄に署名したのは私だ。録音を預けて。原簿の横で、もう一度この声を聞く。検問を開けるよ。"},
    relayDistrict[3],
    {Nagi, "中継器だけを切り離す。朔、録音の最後の子の名前を、あなたの声で読んで。",
        "中継器は私が外す。朔、あの子の名前、潮門まで届けてくれる？",
        "救難灯の回線は開けておく。朔、そのマイクで、最後の子の名前を読んで。"},
    {Saku, "……読みました。潮門の救助機にも届いた。僕は救難灯を抱いて飛びます。ここから先は、汀さんを呼んで。"},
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
    tideworks[3], tideworks[4],
    {Tomoe, "伊織、娘さんには声を返しておやり。私は病棟の灯を落とすわけにいかない。通るなら私を越えな。"},
};
inline constexpr DialogueLine tideworksGate[] {
    tideworks[0],
    {Nagi, "巴、いまの二回、聞こえた？　榊さんがレバーを叩いた。あなたの真下にいる。",
         "巴、レバーを二度叩く音、聞いて。配達に行くと榊さんはいつもそうやって扉を開けてくれた。",
         "巴、ポンプの音に二回だけ打音が入った。榊さんのいる側から。そっちの回線にも回す。"},
    {Iori, "こちらにも二度、入った。榊さん、灯を見ててください。今、病棟の水位を確かめます。"},
    tideworks[3],
    {Nagi, "榊さん、聞こえたよ。レバーはもう少しだけお願い。巴、汀さんが教えてくれた古い水路を使おう。"},
    {Tomoe, "返事を聞いた。『逆潮』で弁を押さえる。送電中はこいつの砲も落とせないよ。それでも聖堂へ行くかい。"},
};
inline constexpr DialogueLine tideworksBoth[] {
    tideworks[0], tideworksGate[1], tideworksVoices[2], tideworks[3], tideworksGate[4],
    {Tomoe, "伊織、娘さんにも聞かせてやんな。この返事を。病棟側は私が押さえる。列車の回線は聖堂まで通しとくよ。"},
};
inline constexpr DialogueLine cathedral[] {
    {Haruna, "『センチネル』の榛名です。硯の白紙が届いた。ここに誰の名も書けなければ、夜明けに潮門の電気は落ちます。"},
    {Nagi, "榛名さん、待って。運転席に甲斐さんがいた。変電所には榊さんがいる。",
         "榛名さん、私の配達帳には甲斐さんと榊さんの署名がある。あなたの名簿に二人はいる？",
         "榛名さん、応答なしと在留者ゼロは別の記録よ。署名前に、もう一度あの二人を呼ばせて。"},
    {Haruna, "私も二人を知ってる。昔の名簿ならここにある。今あの扉の向こうに人がいると、誰が署名できる？"},
    {Nagi, "じゃあ最初は私の名前を。凪。変電所に降りて、榊さんの扉を叩きます。"},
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
    {Nagi, "律、送電をつなぎ直して。榊さんが手を離すまで、迎撃機は私が引き受ける。",
        "律さん、送電をお願い。凪、榊さんの声を聞いてて。私はあの機を手動盤から引き離す。",
        "律さん、手動盤へ。凪は回線を開けておいて。榛名さん、そっちへ行くよ。"},
    {Haruna, "在留者、一名。榛名の名で訂正します。迎撃が切れるまで機首を外に振る。私の翼の内側を抜けて。"},
};
// After the Sentinel falls. The tide gate keeps its power and Sakaki can let go of the lever.
inline constexpr DialogueLine epilogue[] {
    {Iori, "聖堂の応答が消えた。潮門の送電、手動側に戻ってる。……榊さん、聞こえますか。"},
    {Nagi, "もうレバーから手を離していいよ、榊さん。ここを無人だなんて、誰にも言わせない。"},
    {Ritsu, "硯さんの白紙を広げた。今度は乗った人が自分で名前を書く。私の署名は、その下に置くよ。"},
    {Nagi, "律、書き直すところは二重線でいいよ。最初に書いた人の名前も、読めるようにしておこう。"},
    {Iori, "長谷川から伝言だ。踏切にいるってさ。片方の靴を、まだ持ってる。"},
    {Nagi, "うん、帰りに寄ろう。あの子が待ってる。",
        "凪、踏切まで乗ってきな。最後の一軒は二人で届けよう。",
        "凪、帰りの航路に踏切を入れて。操縦は任せて。靴はあなたが手渡して。"},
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
    case midbossScene(2): return story.carriageVoice ? std::span{wireVoices} : std::span{wireSurvey};
    case midbossScene(3): return story.carriageVoice ? std::span{tuningVoices} : std::span{tuningRoom};
    case midbossScene(4): return story.gateLink ? std::span{buoyGate} : std::span{buoyWatch};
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

struct DialogueCast {
    Speaker protagonist;
    std::optional<Speaker> ally, opponent;
};

inline constexpr DialogueCast dialogueCast(int scene, StoryState story, Pilot pilot, int index) {
    const auto protagonist = pilot == Pilot::Kohaku ? Speaker::Kohaku :
                             pilot == Pilot::Shion ? Speaker::Shion : Speaker::Nagi;
    DialogueCast cast{protagonist, {}, {}};
    const auto lines = dialogueFor(scene, story);
    if (lines.empty()) return cast;
    // The craft on an encounter channel stays connected when a friendly voice cuts in.
    if (scene != EpilogueScene) cast.opponent = lines.front().speaker;
    for (int i = 0; i <= index && i < static_cast<int>(lines.size()); ++i) {
        const auto voice = pilotDialogueLine(scene, story, pilot, i).speaker;
        if (voice != cast.protagonist && voice != cast.opponent) cast.ally = voice;
    }
    return cast;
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
