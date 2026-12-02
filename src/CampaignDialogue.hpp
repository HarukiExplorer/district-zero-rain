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
                     Anzu, Gen, Toko, Migiwa, Suzuri, Rikka, Sae };

struct DialogueLine {
    Speaker speaker;
    std::string_view text;
    // Lines from the pilot at the controls can have a reply for each relief pilot.
    std::string_view kohaku{}, shion{};
    bool soundsFloodSiren{};
};

inline constexpr int bossSpeakerSector(Speaker speaker) {
    switch (speaker) {
    case Speaker::Hasegawa: return 1;
    case Speaker::Tsubame: return 2;
    case Speaker::Saku: return 3;
    case Speaker::Tomoe: return 4;
    case Speaker::Haruna: return 5;
    case Speaker::Sae: return 6;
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
    case Speaker::Rikka: return 6;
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
    case Speaker::Sae:
    case Speaker::Haruna:   return bossFor(bossSpeakerSector(speaker)).pilotName;
    case Speaker::Anzu:
    case Speaker::Gen:
    case Speaker::Toko:
    case Speaker::Migiwa:
    case Speaker::Rikka:
    case Speaker::Suzuri:   return midbossFor(midbossSpeakerSector(speaker)).pilotName;
    }
    return {};
}

namespace dialogue {
using enum Speaker;

inline constexpr DialogueLine prologue[] {
    {Nagi, "「零番街、避難完了」。堤防駅で最後に降りた子が、こっちを見上げていた。手袋を脱いで、私も手を振った。"},
    {Nagi, "帰ろうとしたら、最後尾の赤い灯が消えた。同じところに白い灯が二つ。七両目だけが、今来た線路を戻っていく。"},
    {Nagi, "「甲斐さん。まだ誰か降りてないの？」って運転士に聞いた。そしたら「みんな降りたよ。これから乗る人がいる」って。"},
    {Nagi, "病棟に水が入らないように、変電所でポンプを回していた夜勤の人たち。迎えの車は旧道で水につかって、そこまで行けない。"},
    {Nagi, "列車なら行ける。けど、帰りも通る線路には水門がある。潮が上がって扉が下りたら、七両目は街の側に取り残される。"},
    {Nagi, "私は手袋をはめ直して、無線を取った。「甲斐さん、上を見て。迎えに行こう。帰りもその屋根の上にいるから」",
        "琥珀が前の席を指で叩いた。私は後席で無線を取る。「甲斐さん、上を見て。琥珀と私も、迎えに行くよ」",
        "前の席の紫苑が、私の無線に運転席の音をつないだ。「甲斐さん、上を見て。紫苑と私も、迎えに行くよ」"},
};

inline constexpr DialogueLine ticketBarrier[] {
    {Anzu, "集札機『切符鋏』の杏です。七両目の窓際に切符が一枚。堤防駅で降りた子の忘れ物？"},
    {Nagi, "伊織さんの娘さんが置いていったの。「これから乗る人、切符持ってないでしょ」って。",
        "伊織さんの娘さんからの預かり物だよ。届け先は、変電所でこれから乗る人。",
        "駅を出る前に声を拾ったよ。伊織さんの娘さんが「次に乗る人の分」って。"},
    {Anzu, "うちで売った往復券だ。帰りの分が残ってる。甲斐さん、次の人が座るまで、そこに置いといてね。"},
    {Nagi, "杏さん、踏切にまだ傘がひとつ。あの人、レールの手前で足が止まってる。"},
    {Anzu, "街灯が消えちゃったの。……ほら、私の灯りが足元に届くと、一歩ずつ歩けるでしょう。"},
    {Iori, "七両目は踏切の手前に止まった。杏、そのまま照らしてあげて。甲斐も運転席で待ってる。"},
    {Nagi, "歩道の上、封鎖機が砲を向けた！　杏さん、その鋏で砲身を上に向けられる？",
        "杏さん、傘の上に封鎖機！　その砲身を挟んで。上を向いたら私が撃つ。",
        "杏さん、頭の上で封鎖機の照準音がした。鋏で砲を押さえて。こっちで狙う。"},
    {Anzu, "つかんだ！　私が上を向けてるうちに、その砲を壊して！　歩道は私が照らす！"},
};
inline constexpr DialogueLine wireSurvey[] {
    {Gen, "架線検測機『綱渡り』の弦だ。切れた線をつかんだはいいが、七両目の屋根にも引っかかってる。"},
    {Nagi, "弦さん、そこで巻いたら屋根が裂ける。甲斐さんには運転席から見えないよ。",
        "屋根板がめくれかけてる。弦さん、まだ巻かないで。横から見るよ。",
        "車輪がひとつ継ぎ目を越すたびに、線が張ってる。巻き取りを止めて。"},
    {Gen, "巻き取りは止めた。今度はこっちが引かれてる。急ブレーキをかけられたら、俺は運転席の上に突っ込むぞ。"},
    {Nagi, "甲斐さんにはそのまま走ってもらおう。弦さん、腕から線を放せる？"},
    {Gen, "爪が噛んで開かん。燕が電気を切ってくれたから、巻き取り腕ごと橋の外へ落とせる。"},
    {Nagi, "弦さんは線を持って外へ。下に誰かいる？　そこは見てから撃ちたい。",
        "腕ごと外すよ。落とす先は？　橋の下、保線の人たちがいたはずだよ。",
        "凪、屋根を見てて。弦さん、線をどっちに落とせば下の人に当たらない？"},
    {Gen, "三人とも橋脚の内側だ。外は空いてる。……よし、屋根を越えた。腕を頼む！　俺は三人の所へ降りる。"},
};
inline constexpr DialogueLine wireVoices[] {
    wireSurvey[0],
    {Nagi, "澪が沿線電話で聞いてる。屋根を擦る音が後ろに動いたって。今なら線を外せるよ。",
        "澪、電話をそのままに。弦さん、屋根を擦る音がすぐそこまで来たよ。",
        "澪の受話器を聞いて。今の長い音、屋根を擦ってる。巻かずに横へ振れる？"},
    wireSurvey[2], wireSurvey[3], wireSurvey[4], wireSurvey[5],
    {Gen, "三人とも橋脚の内側。俺は外へ振るぞ。……澪さん、屋根の音がやんだ？　よし、腕を頼む！"},
};
inline constexpr DialogueLine tuningRoom[] {
    {Toko, "『音叉』の透子です。いま塔から流れたでしょ。「東口は水没。乗せるなら西へ」って。"},
    {Nagi, "うん。甲斐さんはまだ高架の分岐にいるよ。西へ入ってって伝えていいの？",
        "西に車両を入れたら、すぐには戻せないよ。透子さん、それ、いつの案内？",
        "二度とも「西へ」のあとで同じ息を吸った。透子さん、これ、いつの声？"},
    {Toko, "待って。それを吹き込んだの、昨日の私なの。西のホームがまだ乾いてた時の声。"},
    {Nagi, "その後ろで誰か「こちら」って言ったよ。……また「東口は水没」に戻っちゃった。"},
    {Toko, "汀だ。変電所まで艇で見に行ってくれたのに、私の録音が繰り返すたび、あの子の声が途切れる。"},
    {Nagi, "毎回、最後まで流してたんだね。誰かが聞いてると思って？"},
    {Toko, "前にね、霧で迷った船が、三度目の放送で港に帰れたの。それを思うと、止めるのが怖くて。"},
    {Nagi, "今度は私たちが聞く番だよ。現地の汀さんに、どのホームへ迎えを出せばいいか聞こう。"},
    {Toko, "うん。受信器は私が預かる。『音叉』の翼はまだ自動で送信してる。あの翼を止めて。"},
};
inline constexpr DialogueLine tuningVoices[] {
    tuningRoom[0],
    {Nagi, "澪にも沿線電話で聞いてもらった。西って言うたび、同じところで息を吸ってるね。",
        "澪から電話。「西へ」の声が、後ろの咳までそっくりだって。いつの案内？",
        "澪の受話器を片耳に、塔の音をもう片耳に入れた。息継ぎまで重なる。これ、録音でしょう。"},
    tuningRoom[2], tuningRoom[3], tuningRoom[4], tuningRoom[5], tuningRoom[6],
    {Nagi, "澪、甲斐さんに分岐で待ってって伝えて。現地の汀さんに聞いてから、迎えのホームを決めよう。"},
    {Toko, "澪さん、受話器は運転席へ持っていって。受信器は私が預かる。『音叉』の送信翼を止めて。"},
};
inline constexpr DialogueLine buoyWatch[] {
    {Migiwa, "『浮標』の汀。中央ホームの黄色いクレーン、見える？　夜勤の子が一人、下の梯子に残ってる。"},
    {Nagi, "見えた。あと一段で靴が水につく。私が上で照らすから、艇を寄せられる？",
        "梯子の子、片手しか使えてない。私の翼の灯りで足元を照らすよ。",
        "一人分の呼笛、拾った。灯りをそっちに振る。汀さん、艇を入れられる？"},
    {Migiwa, "私の隣の席は空けてある。でも、波で流れてきた網が邪魔でね。艇をあと少し寄せられない。"},
    {Nagi, "網の端に白い管が絡んでる。汀さん、いま網を引いたら、管の継ぎ目も動いたよ。"},
    {Migiwa, "うん、手を離した。あの管、病棟に酸素を送ってる。抜けたら、こっちからはつなぎ直せない。"},
    {Nagi, "管は引っ張れないね。汀さん、艇でかばえる？　留め金はこっちで外す。",
        "その子、梯子を握り直した。汀、艇を寄せて。私が網を外すよ。",
        "汀さん、管を艇の陰へ。留め金は見えてるよ。凪、梯子の人を見てて。"},
    {Migiwa, "管を艇の腹でかばったよ。網さえ外れたら、あの子の手まで届く。お願い！"},
};
inline constexpr DialogueLine buoyGate[] {
    buoyWatch[0],
    {Nagi, "さっき榊さんと話せた。夜明けに西の職員ホームへ出るって。この人は今すぐ引き上げよう。",
        "榊さんの迎えは夜明け、場所は西。いま艇に乗せるのは梯子の子だね。",
        "地下の榊さんからは返事が来た。いまの呼笛は別の人。梯子の上だよ。"},
    buoyWatch[2], buoyWatch[3], buoyWatch[4], buoyWatch[5],
    {Migiwa, "所長の迎えは朝だね。今はこの子。管は艇の腹に入ったよ。網を外して、私が手を取る！"},
};
inline constexpr DialogueLine waxArchive[] {
    {Suzuri, "『封蝋』の硯だ。ここは聖堂だぞ。あんたたち、七両目についてたんじゃなかったのか？"},
    {Nagi, "七両目は水門の手前。夜勤班が乗ってる。ここへ来たのは私たちだけだよ。",
        "甲斐さんには水門の前で待ってもらった。こっちは榛名機を追って聖堂まで来たの。",
        "七両目は水門で停車中。甲斐さんの無線はそこから聞こえる。飛んできたのは私たちだけ。"},
    {Iori, "榛名機が聖堂の屋上に着けば、ここから扉を下ろせる。それで迎撃機に先行してもらった。"},
    {Suzuri, "なら、現地の巴も扉を動かせるよう、手動盤を開けておこう。律さん、この原簿を見てくれ。"},
    {Ritsu, "『避難完了』。私が署名しました。夜勤班には別便が出ると聞いて、住民の列車を先に出した。"},
    {Suzuri, "その車は来なかった。……時刻を消したせいで、家族に待つ駅を教えてやれなかったことがあってね。"},
    {Ritsu, "最初の署名は残してください。その下に『救援車未着。夜勤班は七両目で堤防駅へ』。時刻と署名を送ります。"},
    {Suzuri, "届いた。これなら朝、家族に行き先を教えてやれる。封を切るぞ。外側の無人砲が動く。"},
    {Suzuri, "手動盤は律さんに預ける。私は原簿を引き抜く。砲のついた殻をはがしてくれ。"},
};
inline constexpr DialogueLine waxVoices[] {
    waxArchive[0],
    {Nagi, "七両目は水門の前だよ。澪が車内で電話を取ってくれる。甲斐さんには、そこで待ってって伝えた。",
        "七両目は水門で待ってる。澪が直した沿線電話、車内でちゃんと鳴るよ。",
        "澪の沿線電話は七両目にある。水門で待つように伝えた。迎撃機だけが先行してる。"},
    waxArchive[2], waxArchive[3], waxArchive[4], waxArchive[5], waxArchive[6], waxArchive[7],
    {Suzuri, "沿線電話の呼出先も書き添えた。原簿はこちらで守る。砲がついた外殻だけ、頼む。"},
};
inline constexpr DialogueLine waxGate[] {
    waxArchive[0],
    {Nagi, "七両目は水門の前。乗ってないのは地下の榊さん一人。朝、西の職員ホームへ迎えに行く。",
        "夜勤の人たちは水門で足止め。所長さんだけ、朝になったら西へ迎えに行く約束だよ。",
        "列車は水門で待機。地下から榊さんが『朝、西の職員ホーム』って。そこは私たちが迎えに行く。"},
    waxArchive[2], waxArchive[3], waxArchive[4], waxArchive[5], waxArchive[6], waxArchive[7],
    {Suzuri, "西の職員ホーム、当直一人。そこは迎えに行く人に渡そう。原簿を抜く、外殻を撃て。"},
};
inline constexpr DialogueLine waxBoth[] {
    waxArchive[0],
    {Nagi, "七両目は水門の前。夜明けには沿線電話で呼び戻せる。榊さんが待つ西の職員ホームへ。",
        "水門の前で待ってもらってる。西に榊さん、迎えは澪の電話で頼める。今の七両目を先に通そう。",
        "水門で夜勤班が待ってる。この七両目を、明け方には電話で呼び戻せる。榊さんが待つ西のホームへ。"},
    waxArchive[2], waxArchive[3], waxArchive[4], waxArchive[5], waxArchive[6], waxArchive[7],
    {Suzuri, "迎えの場所と電話の符号、同じ頁に残した。さあ、この原簿を抜く。封鎖装甲の砲を頼む。"},
};

inline constexpr DialogueLine oldQuarter[] {
    {Hasegawa, "『番犬』の長谷川だ。この先は単線だ。七両目は赤で止まったが、向かいの保線車はブレーキが利かん。"},
    {Nagi, "甲斐さんが、荷扱い線なら一両入るって。赤の向こうの転轍機、私が先に切り替える。",
        "あの脇線、昔そこで荷を降ろしたよ。一両なら収まる。私が先に転轍機へ行く。",
        "甲斐さんから「脇線なら一両入る」。聞こえた。切り替えたらすぐ合図する。"},
    {Hasegawa, "脇へ入れるのは、どっちだ？"},
    {Nagi, "止まれるほう。七両目をいったん脇に入れれば、下ってくる保線車はまっすぐ通れる。"},
    {Hasegawa, "切り替えを戻す前に保線車が来たら？　あの脇線の先は車止めだ。俺はここで、番犬で受け止める。"},
    {Ritsu, "水が白線まで来たら鉄道水門が下りる。夜勤班を乗せた帰りも、そこをくぐらなきゃならない。"},
    {Nagi, "長谷川さん、一人で保線車を受けたらあなたも潰れる。番犬の腕を外して、七両目を先に逃がそう。",
        "あの重さを一人で受ける気？　番犬の腕を外して脇線を開けるよ。七両目なら、あそこに収まる。",
        "甲斐さんにもこの無線が聞こえてる。私が番犬の腕を外したら、七両目を脇線へ。"},
    {Nagi, "最後尾が入りきったら、ここから私が知らせる。本線に戻すのは長谷川さん、あなたに頼みたい。"},
    {Hasegawa, "固定腕に手を出すなら止めるぞ。保線車の運転席にも一人いる。俺にはそいつの顔が見えてる。"},
};
inline constexpr DialogueLine viaduct[] {
    {Tsubame, "『渡り鴉』の燕。弦は橋脚に降りた。切れた架線の下に、うちの班がまだ三人いる。"},
    {Nagi, "七両目の電池じゃ、次の上りは越せない。給電盤の前まで行かせて。そこで合図を待つから。",
        "あの上りはきついよ。電池が尽きる前に給電盤に着きたい。三人が降りるまで手は出さない。",
        "七両目から電池の警報。給電盤に寄らせて。弦さんの声を聞いてから電気を戻す。"},
    {Tsubame, "そこからは橋の上しか見えないだろ。線路のすぐ下にはしごがある。最後の一人が降りたか、分かる？"},
    {Nagi, "……ここからじゃ見えない。弦さん、はしごの下で見てて。一人降りるたびに、こっちにも聞こえる声で数えて。"},
    {Tsubame, "前も「作業終了」って無線が来た。電気を戻しかけたら、はしごに一人残ってたよ。"},
    {Iori, "弦がはしごの下に着いた。七両目は坂の手前。合図ひとつで列車を出せるよう、今のうちに盤を空けてくれ。"},
    {Nagi, "渡り鴉の翼をどけたい。スイッチは燕に任せる。弦さんが三人まで数えたら、あなたが電気を戻して。"},
    {Tsubame, "三人の靴が橋脚に着くまで、給電盤は私が守る。迎撃機、その翼に手を出すなら撃つよ。"},
};
inline constexpr DialogueLine viaductVoices[] {
    viaduct[0],
    {Nagi, "澪から電話。七両目、坂の手前で電池が尽きそうだって。私が先に給電盤へ行く。",
        "澪に電話で聞いたよ。電池がもつのは坂の下まで。三人が降りたら私から列車に合図する。",
        "沿線電話に電池の警報が入った。給電盤まで行かせて。弦さんの合図を澪にもつなぐ。"},
    viaduct[2], viaduct[3], viaduct[4],
    {Iori, "弦がはしごの下だ。澪、受話器を甲斐の所へ。弦が数える声を、坂の手前で待つ甲斐にも聞かせてやってくれ。"},
    viaduct[6],
    {Tsubame, "その電話はつないでて。三人降りたら私から七両目に知らせる。それまでは、この翼をどける気はないよ。"},
};
inline constexpr DialogueLine relayDistrict[] {
    {Saku, "中継機『反響』の朔です。待って、塔の電源は落とさないで！　僕の翼で病棟の電話をつないでるんです。"},
    {Nagi, "高架で列車が待ってる。変電所のどのホームなら乗れるか、現地の汀さんに聞きたい。",
        "朔、どこへ迎えを出せばいい？　甲斐さんは分岐で待ってる。汀さんに聞かせて。",
        "透子さんの録音がやんだ。今の変電所の声を拾いたい。朔、汀さんの回線はどれ？"},
    {Saku, "少し聞いて。「先生、薬の量をもう一度お願いします」。あの看護師さん、返事を待ってるんです。"},
    {Nagi, "いま汀さんを呼ぶと、その人に先生の返事が届かなくなるの？"},
    {Saku, "ええ。今のまま翼を列車の回線に切り替えたら、向こうの受話器は無音になります。"},
    {Ritsu, "屋上に、病棟と直接話せるアンテナがあったね。朔、まだ使える？"},
    {Saku, "つないでみます。……『はい、分かりました』。いまの声、屋上でも聞こえました！"},
    {Nagi, "よかった。病棟はそのままお願い。飛んでくる翼は私が引き受ける。",
        "朔、そのまま受話器を持ってて。飛んでくる翼はこっちで引き受けるよ。",
        "屋上でも同じ返事、私にも聞こえたよ。朔、その回線をつないだまま翼を切り離して。"},
    {Saku, "翼を切り離します。自動迎撃が動くから気をつけて。静かになったら、僕から汀さんを呼びます。"},
};
inline constexpr DialogueLine relayVoices[] {
    relayDistrict[0],
    {Nagi, "沿線電話の先で澪も待ってる。誰かがホームで呼んでるんだ。甲斐さんにその声を渡したい。",
        "列車には私から電話できる。足りないのは現地の声だけ。朔、汀さんを呼んでくれる？",
        "澪との電話は別の回線で通ってる。汀さんの声が届けば、列車へそのまま返せるよ。"},
    relayDistrict[2], relayDistrict[3], relayDistrict[4], relayDistrict[5], relayDistrict[6], relayDistrict[7],
    {Saku, "澪さん、電話を甲斐さんに。翼を切り離すと自動迎撃が動きます。それが収まったら汀さんにつなぐよ。"},
};
inline constexpr DialogueLine tideworks[] {
    {Tomoe, "『逆潮』の巴だよ。汀が梯子の子を連れてきた。これで七両目に乗る夜勤班は、みんなそろった。"},
    {Nagi, "七両目が中央ホームに着いた。甲斐さんが戸を開けたのに、先頭の人が立ち止まったよ。どうしたの？",
        "甲斐さんが手を伸ばしてるのに、誰も車両に渡れない。巴、そっちから足元が見える？",
        "扉が開く音がした。……足音が続かない。巴さん、ホームで何が起きてるの？"},
    {Tomoe, "ホームの縁が水の下さ。見な、靴の先で探ってる。あと一歩なのに、どこに足を置いたらいいか見えないんだ。"},
    {Iori, "甲斐から『ここで戸を開けて待つ』。帰りに列車がくぐる鉄道水門は、まだ上がってる。"},
    {Tomoe, "ホームの水だけなら、足元の小さな排水弁から抜ける。でも、その先にあるのは病棟の一階だ。"},
    {Nagi, "あの一階には、まだ患者さんがいるよ。ほかに水を逃がせる場所はある？"},
    {Tomoe, "……私の整備庫。ホームより一段低い。今は誰もいない。古い予備ポンプが一台あるだけ。"},
    {Nagi, "あのポンプ、この前の停電で病棟の水をくみ出してくれたよね。少し待てば運べる？"},
    {Tomoe, "父が台を溶接して、私が配管したんだ。外すだけで半日だよ。……よく働いたね、あいつ。"},
    {Ritsu, "巴、地下にいる榊所長は？　この車両を出したら、あの人を残すことになる。"},
    {Iori, "所長は病棟のポンプを回してる。鉄道水門が閉まったら上の退避室へ。朝まで待てる部屋だ。"},
    {Tomoe, "よし。整備庫に水を入れるよ。『逆潮』の装甲弁を割って。足元が見えたら、私が最後の人を乗せる。"},
};
inline constexpr DialogueLine tideworksVoices[] {
    tideworks[0], tideworks[1], tideworks[2], tideworks[3], tideworks[4], tideworks[5],
    tideworks[6], tideworks[7], tideworks[8], tideworks[9],
    {Iori, "所長は水門が閉じたら上の退避室へ。澪の沿線電話なら朝も車両を呼べる。迎えの場所はまだ分からない。"},
    {Tomoe, "澪、電話で甲斐さんに『足元が見えるまで待って』って。整備庫に水を流す。私の装甲弁を割って！"},
};
inline constexpr DialogueLine tideworksGate[] {
    tideworks[0], tideworks[1], tideworks[2], tideworks[3], tideworks[4], tideworks[5],
    tideworks[6], tideworks[7], tideworks[8], tideworks[9],
    {Iori, "所長の返事は聞いた。水門が閉じたら上へ。夜が明けたら西の職員ホームで迎えを待つそうだ。"},
    {Tomoe, "所長、西で待ってて。夜勤の子たちは先に乗せるよ。『逆潮』は整備庫に向けた。装甲弁を割って！"},
};
inline constexpr DialogueLine tideworksBoth[] {
    tideworks[0], tideworks[1], tideworks[2], tideworks[3], tideworks[4], tideworks[5],
    tideworks[6], tideworks[7], tideworks[8], tideworks[9],
    {Iori, "所長は水門が閉じたら上へ。朝の迎えは西の職員ホームだ。車両は澪の沿線電話で呼び戻せる。"},
    {Tomoe, "迎えは朝、西だね。今はこのホームの子を帰そう。整備庫を開けるよ。私の装甲弁を割って！"},
};
inline constexpr DialogueLine cathedral[] {
    {Haruna, "『センチネル』の榛名です。鉄道水門に七両目の前照灯が当たってる。……私にも見えています。"},
    {Nagi, "水はまだ赤線に届いてない。あの一両がくぐるまで、屋上に降りないで。",
        "夜勤の人たち、手すりを握ったまま待ってるよ。一両が通るまで、そこへ降りないで。",
        "七両目は水門の手前で停車。榛名さん、接点に着く前に甲斐さんを走らせたい。"},
    {Haruna, "水位標は読める？　下の白い線。あれが水に隠れたら扉を下ろす。巴が止めたのはその途中よ。"},
    {Nagi, "上の赤い線はまだ見える。あそこまでに下ろし始めれば間に合うんでしょう？"},
    {Haruna, "すんなり下りればね。前に扉が片側だけ噛んだ夜は、白で下ろして、閉じきった時には赤だった。"},
    {Haruna, "その晩は、病棟のベッドを一つずつ二階へ上げたの。もし今日も扉が噛んだら？"},
    {Nagi, "間に合うとは言えない。赤に触れたら私が「閉めて」って言う。最後尾がまだ向こうでも。"},
    {Haruna, "……甲斐さんにも、今の声は聞こえてるわよ。"},
    {Nagi, "うん。この回線を開けておく。私が窓も水位も見てるから、甲斐さんは前を見て。"},
    {Nagi, "甲斐さん、私が榛名機の前に出たら発車して。七両目が通るまで、ここの接点を守る。",
        "凪、最後尾を頼む。私が榛名機の前に出たら、甲斐さんに発車の合図を。",
        "凪の声は列車まで届いてる。私が榛名機の前に出たら発車だよ、甲斐さん。"},
    {Haruna, "窓の中の顔が見えるところで、それを言える？　……私は白線で閉める。降下します。"},
};
inline constexpr DialogueLine cathedralVoices[] {
    cathedral[0],
    {Nagi, "澪が、明け方にもこの一両を呼べるようにしてくれた。まずは乗ってる人たちを帰したい。",
        "あの一両には、もう一度迎えの仕事がある。夜勤の人たちが通るまで、接点を空けてほしい。",
        "七両目の呼出符号、朝の迎えのために控えてある。まず堤防駅に帰そう。いまだけ待って。"},
    cathedral[2], cathedral[3], cathedral[4], cathedral[5], cathedral[6], cathedral[7], cathedral[8], cathedral[9],
    {Haruna, "その電話から「まだ閉めないで」って聞こえても？　……私は白線で閉める。"},
};
inline constexpr DialogueLine cathedralGate[] {
    cathedral[0],
    {Nagi, "車内に夜勤班がいる。榊さんが一人残って排水してる。あと一両ぶんだけ待って。",
        "所長さんは私たちに迎えを頼んだよ。朝まで待たせる分、今の一両は帰したい。",
        "地下から榊さんの声を聞いた。ポンプはまだ動く。七両目が通る間だけ待って。"},
    cathedral[2], cathedral[3], cathedral[4], cathedral[5], cathedral[6], cathedral[7], cathedral[8], cathedral[9],
    {Haruna, "地下の榊さんも、その赤線に命を預けてるのよ。私には使い切れない。……そこを通して。"},
};
inline constexpr DialogueLine cathedralBoth[] {
    cathedral[0],
    {Nagi, "車内から澪の声。地下からは榊さんの声。両方聞いたよ。まずこの一両を帰したい。",
        "西の職員ホームに朝の迎えを出すよ。そのためにも、この七両目を堤防駅へ帰したい。",
        "夜明けに榊さんが待つ場所も、列車を呼ぶ電話もある。今はその七両目を通して。"},
    cathedral[2], cathedral[3], cathedral[4], cathedral[5], cathedral[6], cathedral[7], cathedral[8], cathedral[9],
    {Haruna, "私だって朝の迎えを見たいわ。でも水が来てからじゃ、病棟のベッドは運べない。ここで閉める。"},
};

// At dawn the signed closing time belongs to every route. The two independent
// calls determine who knows where to go and whether the carriage can be summoned.
inline constexpr DialogueLine epilogue[] {
    {Ritsu, "七両目が堤防駅に着いたよ。最後の人が降りるまで、甲斐さん、ずっと戸のそばに立ってた。"},
    {Nagi, "榛名さんは？　機体から出たところまでしか見えなかった。"},
    {Ritsu, "無事だよ。さっき硯が原簿を持ってきた。私の字の下、最後の一行を読んで。"},
    {Nagi, "『最後尾の通過を確認。鉄道水門、閉鎖』。実際に閉めた時刻と、榛名さんの署名だ。"},
    {Iori, "夜が明けた。水位は白線の下。鉄道水門が上がるよ。"},
    {Nagi, "甲斐さん、沿線電話、まだ鳴る？　西の職員ホームに一人。迎えをお願い。"},
    {Iori, "うちの子が駅で聞いてる。あの窓際の切符、次の人も使えるかって。"},
    {Ritsu, "甲斐さん、もう行き先の札を裏返してる。杏、切符鋏を持って乗るんだよ。"},
};
inline constexpr DialogueLine epilogueRollCall[] {
    epilogue[0], epilogue[1], epilogue[2], epilogue[3],
    {Ritsu, "杏、鉛筆をもう一本。夜勤の人、降りた順に名前を。……榊所長の行は空けておくね。"},
    {Iori, "所長は水門が閉まるまでポンプ当番だった。上の退避室からは東と西、二つの職員口へ出られる。"},
    {Nagi, "明るくなった。じゃあ東から回るよ。榊さんに会って、ここに名前を書いてもらおう。", "凪、東へ降りよう。西へ抜ける道は私が知ってる。",
        "東へ降りるよ。凪、私が西の呼び出しも聞いてる。"},
};
inline constexpr DialogueLine epilogueVoices[] {
    epilogue[0], epilogue[1], epilogue[2], epilogue[3],
    {Iori, "澪が沿線電話の受話器を、降りたばかりの子に渡したよ。自分で所長を呼びたいんだって。"},
    {Ritsu, "『所長、こっちに毛布ありますから』。あの子が残してた一枚、そういうことだったのか。"},
    {Nagi, "東と西、どっちから出るか分からない。甲斐さんは駅で待って。職員口は私たちが回るよ。"},
};
inline constexpr DialogueLine epilogueGate[] {
    epilogue[0], epilogue[1], epilogue[2], epilogue[3],
    {Iori, "西の職員ホーム、階段が水から出た。所長が待つって言ってた場所だ。着陸できるよ。"},
    {Ritsu, "降りたばかりの新人がタオルをくれたよ。『所長に渡して』って。凪、持っていって。"},
    {Nagi, "うん。今度は私が二度、叩く番。", "西に降ろすよ。凪、ノックはあんたに任せた。",
        "階段のそばに降りる。凪、エンジンを切ったら扉を叩いて。"},
};

// Sentinel radio cues run at bars 1, 4, 8 and immediately after the fatal hit.
inline constexpr DialogueLine bossLines[] {
    {Haruna, "七両目が発車した。接点を空けなさい。"},
    {Iori, "地下のポンプ、動いてる。水位、白線を四センチ越えた。"},
    {Nagi, "前照灯が扉の下に入った。まだ、最後尾が残ってる！"},
    {Haruna, "閉鎖器が外れた。……榛名、脱出します。"},
};
inline constexpr DialogueLine bossWithoutGate[] {
    bossLines[0],
    {Iori, "水位標、こちらで読める。白線を四センチ越えた。"},
    bossLines[2], bossLines[3],
};
inline constexpr DialogueLine extraPrologue[] {
    {Nagi,"七両目が堤防を渡った、その翌朝。窓を開けたら、外に干した手袋から湯気が立っていた。",
     "七両目が堤防を渡った、その翌朝。濡れた配達鞄を裏返すと、底から切符が一枚落ちた。",
     "七両目が堤防を渡った、その翌朝。久しぶりに、屋根を叩く雨音のない録音が取れた。"},
    {Nagi,"六時。晴れた空で洪水のサイレンが鳴った。観測環の雨量計だけが、昨夜と同じ速さで回っている。",
     "六時。朝便に荷を積み始めたところで洪水警報が鳴った。空は晴れているのに。",
     "六時。洪水警報のあとに、かすかな声が入った。昨日と同じ雨量。同じ時刻。同じ咳払い。",true},
    {Nagi,"無線の向こうで女の人が言った。「空が見える人、雨が降っているか教えて」。私は手袋をはめた。自分で見てくる。",
     "観測環から女の人の声がした。「そっちから空が見える？」。見えるよ。返事が届くところまで飛んでいく。",
     "女の人が聞いた。「今朝の音、持ってきてくれる？」。録音機を膝にくくった。今度は空から届けよう。"},
};
inline constexpr DialogueLine starGauge[] {
    {Rikka,"こちら測星儀、律花です。私の高度まで来たら、翼を水平にして。外輪の向こう、雲の底が見えますか。"},
    {Nagi,"見えるよ。雲の下は晴れてる。雨量計はどう？","見えてる。配達鞄を干せるくらいだよ。そっちの雨量計は？","雲底は抜けています。そちらのマイクには、同じ咳が二度入った。録音ですか？"},
    {Rikka,"その通り。外のセンサーが壊れて、昨夜の観測が一周して戻ってきた。あと十分で街の防潮扉が閉まります。"},
    {Nagi,"地上に手で止めてもらおう。","今ならまだ荷台も線路の上だよ。地上から止められる？","地上の回線は生きてる。そっちで止められませんか？"},
    {Rikka,"その回線も観測波に埋まってます。私が測星儀を回す。光が切れた所から、翼の送信板を一枚ずつ落として。"},
    {Nagi,"あなたはどこに？","操縦席まで切る気はないよ。どっちの翼から？","律花さん、操縦席の位置を声で送って。"},
    {Rikka,"中央の青い灯の下。そこは外して。送信板を外せば、内輪にいる冴さんに声が届く。回すよ！"},
};
inline constexpr DialogueLine celestialClock[] {
    {Sae,"天球儀の冴。測星儀の風切り音が止まった。律花は？"},
    {Nagi,"無事だよ。送信板を外して、いま地上を呼んでる。警報を止めに来た。","律花なら手を振ってたよ。冴さん、地上の線路から車が出切ってない。","律花さんの呼吸音をこちらで拾っています。冴さん、今なら地上へ送れます。"},
    {Sae,"地上にはもう一つ雨域がある。街が晴れたからって、山に降った分まで帳消しにはできない。だから私は扉を開けろとは言えない。"},
    {Iori,"上流の人に量水標を読んでもらいました。白線より下。五分前も、たった今もです。"},
    {Sae,"……その声を警報の代わりに流そう。内輪を手で止める。止めた途端、十枚の鏡が最後に見た雨を一斉に地上へ返す。"},
    {Nagi,"鏡は私が引き受ける。冴さんは上流の声を流して。","なら私が鏡を引き受ける。冴さん、荷を降ろす人たちにその声を届けて。","上流の声、受け取りました。冴さんは送話を。反射はこっちで止めます。"},
    {Sae,"止めるよ。……律花、書き出しの時刻を頼む。昨日の紙も捨てないで。ちゃんと昨日の欄に残して。"},
};
inline constexpr DialogueLine observatoryMorning[] {
    {Iori,"開閉指令を取り消しました。堤防の扉、いま通過したトラックで最後です。"},
    {Rikka,"雨量計を手でひと目盛り回したよ。冴さん、紙が動いた？"},
    {Sae,"動いた。昨日の線の隣に、今朝の線が引けた。……上流の当番さん、次の読み上げもお願いできますか。"},
    {Nagi,"返事が聞こえた。「次は六時十五分」。私はその時間を、濡れた手袋の甲に書いた。",
     "返事が聞こえた。「次は六時十五分」。帰ったら、律花に乾いた記録紙を一束届けよう。",
     "返事が聞こえた。「次は六時十五分」。私は録音を止めた。次は、次の声で残したい。"},
};
} // namespace dialogue

inline constexpr int PrologueScene = -1;
inline constexpr int EpilogueScene = 6;
inline constexpr int midbossScene(int sector) { return EpilogueScene + sector; }
inline constexpr int ExtraPrologueScene=-2, ExtraMidbossScene=midbossScene(6), ExtraBossScene=13, ExtraEpilogueScene=14;

inline constexpr std::span<const DialogueLine> dialogueFor(int scene, StoryState story = {}) {
    using namespace dialogue;
    switch (scene) {
    case PrologueScene: return prologue;
    case ExtraPrologueScene: return extraPrologue;
    case ExtraMidbossScene: return starGauge;
    case ExtraBossScene: return celestialClock;
    case ExtraEpilogueScene: return observatoryMorning;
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
    if (pilot == Pilot::Kohaku && !original.kohaku.empty())
        return {scene==PrologueScene ? Speaker::Nagi : Speaker::Kohaku, original.kohaku, {}, {}, original.soundsFloodSiren};
    if (pilot == Pilot::Shion && !original.shion.empty())
        return {scene==PrologueScene ? Speaker::Nagi : Speaker::Shion, original.shion, {}, {}, original.soundsFloodSiren};
    return original;
}

namespace dialogue {

struct RadioReply {
    std::string_view name, text;
};

struct DistrictReport {
    DialogueLine afterMidboss;
    RadioReply afterBoss[3];
};

inline constexpr DistrictReport reports[] {
    {{Anzu, "最後の傘、渡ったよ。甲斐さん、踏切を開けます。"},
     {{"甲斐", "七両目、脇線に入った。"},
      {"長谷川", "よし、本線に戻した。……保線車、通過！"},
      {"長谷川", "甲斐さん、信号を見てくれ。高架まで青だ。"}}},
    {{Gen, "腕が外れた。俺も橋脚に降りたぞ。"},
     {{"弦", "一人、二人……三人。よし、全員降りた！"},
      {"燕", "弦、ありがとう。甲斐さん、電気を戻すよ。"},
      {"甲斐", "車内灯がついた。これなら上れる。"}}},
    {{Toko, "古い放送が止まった。朔、そっちに何が聞こえる？"},
     {{"朔", "病棟、聞こえてます。……汀さん、そっちは？"},
      {"汀", "西も沈んだ！　真ん中の黄色いクレーンの下！"},
      {"甲斐", "中央ホームだな。そっちに分岐を切り替える。"}}},
    {{Migiwa, "網が外れた！　大丈夫、この人は私の艇に乗ったよ。"},
     {{"甲斐", "夜勤班が乗った。堤防駅へ戻るぞ。"},
      {"伊織", "水位、白線。鉄道水門が下り始めた。"},
      {"巴", "非常停止、押したよ。まだ一両くぐれる。"}}},
    {{Suzuri, "手動盤が開いた。律さん、原簿は私が預かります。"},
     {{"甲斐", "抜けた。最後尾も堤防側だ。"},
      {"凪", "閉めて、巴さん。"},
      {"巴", "鉄道水門、閉鎖。……病棟の灯、見えるよ。"}}},
    {{Rikka,"青い灯、見えてる？　私は無事。内輪の周波数を開くよ。"},
     {{"律花","記録紙の継ぎ目、通過。"},{"冴","針が戻った。地上の声をちょうだい。"},{"伊織","観測環、受信しました。"}}},
};

} // namespace dialogue

struct DialogueCast {
    Speaker protagonist;
    std::optional<Speaker> ally, opponent;
};

inline constexpr DialogueCast dialogueCast(int scene, StoryState story, Pilot pilot, int index) {
    if (scene==PrologueScene) return {Speaker::Nagi, {}, {}};
    const auto protagonist = pilot == Pilot::Kohaku ? Speaker::Kohaku :
                             pilot == Pilot::Shion ? Speaker::Shion : Speaker::Nagi;
    DialogueCast cast{protagonist, {}, {}};
    if(scene==ExtraPrologueScene) return cast;
    const auto lines = dialogueFor(scene, story);
    if (lines.empty()) return cast;
    // The craft on an encounter channel stays connected when a friendly voice cuts in.
    if (scene != EpilogueScene && scene != ExtraEpilogueScene) cast.opponent = lines.front().speaker;
    for (int i = 0; i <= index && i < static_cast<int>(lines.size()); ++i) {
        const auto voice = pilotDialogueLine(scene, story, pilot, i).speaker;
        if(scene==ExtraEpilogueScene && (voice==Speaker::Rikka || voice==Speaker::Sae)) {
            cast.opponent=voice;
            continue;
        }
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
        return {Speaker::Kohaku, "七両目の頭が入った。凪、お尻が抜けるまで見てて！"};
    if (index == 2 && pilot == Pilot::Shion)
        return {Speaker::Shion, "車輪の音が扉の下から返った。凪、最後尾を見て！"};
    return story.gateLink ? dialogue::bossLines[index] : dialogue::bossWithoutGate[index];
}

struct StoryEnding {
    std::string_view title, first, second;
};

inline constexpr StoryEnding observatoryEnding{"六時十五分","観測環に新しい記録紙がかかる。次の観測時刻が来て、針がひと目盛り振れた。","冴が窓を開ける。今度は本当に、小さな雨が降っていた。"};

inline constexpr StoryEnding endingFor(StoryState story) {
    switch (story.ending()) {
    case Ending::FirstTrain:
        return {"折り返しの始発", "西の職員ホームで、榊が七両目に乗る。窓際に、あの子の往復券がある。", "「これ、帰りも使えるのか」　杏がうなずく。帰りの欄に、鋏が鳴った。"};
    case Ending::Voices:
        return {"七両目の声", "堤防駅の七両目で、若い作業員が受話器を胸に抱いて待つ。", "窓際の一席に、仲間が畳んだ所長の作業着が置いてある。"};
    case Ending::Knocks:
        return {"二度のノック", "西の職員口。凪が二度叩くと、内側から二度。油のついた手が戸を開ける。", "「あいつ、長靴のまま座席に上がらなかったか」　榊が笑った。"};
    case Ending::RollCall:
        return {"朝の点呼", "降りた順に一人ずつ。榊の行で、杏の鉛筆が止まる。", "朝の雨の中、凪は東の職員口に立つ。手袋を外して、扉を叩いた。"};
    }
    return {};
}

} // namespace neon
