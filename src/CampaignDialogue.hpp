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
    {Anzu, "集札機『切符鋏』の杏です。七両目の窓際に切符が一枚。堤防駅で降りた子の忘れ物？"},
    {Nagi, "伊織さんの娘さんが置いていったの。「これから乗る人、切符持ってないでしょ」って。",
        "伊織さんの娘さんからの預かり物だよ。届け先は、変電所でこれから乗る人。",
        "駅を出る前に声を拾ったよ。伊織さんの娘さんが「次に乗る人の分」って。"},
    {Anzu, "うちの往復券だ。帰りの分が残ってる。……甲斐さん、踏切で待って！　まだ傘がひとつ渡ってる！"},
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
    {Gen, "燕が橋の電気を落とした。俺が機体ごと外へ振る。巻き取り腕を撃ってくれるか。"},
    {Nagi, "屋根から離れたら撃つよ。弦さん、下に誰かいる？",
        "腕の付け根は見えた。落とす先は？　橋の下、保線の人たちがいたはずだよ。",
        "凪、屋根を見てて。弦さん、線をどっちへ落とせば下の班に当たらない？"},
    {Gen, "三人とも橋脚の内側だ。外なら空いてる。……よし、屋根を越えた。腕を頼む！"},
};
inline constexpr DialogueLine wireVoices[] {
    wireSurvey[0],
    {Nagi, "澪が沿線電話で聞いてる。屋根を擦る音が後ろに動いたって。今なら線を外せるよ。",
        "澪、電話をそのままに。弦さん、屋根を擦る音がすぐそこまで来たよ。",
        "澪の受話器を聞いて。今の長い音、屋根を擦ってる。巻かずに横へ振れる？"},
    wireSurvey[2], wireSurvey[3],
    {Gen, "三人とも橋脚の内側だ。外へ振るぞ。……澪さん、音がやんだ？　よし、腕を落としてくれ！"},
};
inline constexpr DialogueLine tuningRoom[] {
    {Toko, "『音叉』の透子です。塔から「東口は水没。乗せるなら西へ」って聞こえたでしょう。"},
    {Nagi, "うん。甲斐さんは高架の分岐で待ってる。今も西に夜勤の人たちがいるの？",
        "西へ入れた車両はすぐには戻せないよ。誰がホームで待ってるの？",
        "二度とも「西へ」のあとで同じ息を吸った。透子さん、これ、いつの声？"},
    {Toko, "昨日の私の録音よ。昔、この放送で船が港に帰れた。止められずにいたら、今度は汀の呼び声をふさいだ。"},
    {Nagi, "汀さんはいま現地にいるんだね。今いる人に聞いてから、列車を動かす。"},
    {Toko, "ほら、また息を吸った。……もういいよ。受信器は私が引き取る。翼の送信を止めて。汀の声を聞きたい。"},
};
inline constexpr DialogueLine tuningVoices[] {
    tuningRoom[0],
    {Nagi, "澪にも沿線電話で聞いてもらった。西って言うたび、同じところで息を吸ってるね。",
        "澪から電話。「西へ」の声が、後ろの咳までそっくりだって。いつの案内？",
        "澪の受話器を片耳に、塔の音をもう片耳に入れた。息継ぎまで重なる。これ、録音でしょう。"},
    tuningRoom[2],
    {Nagi, "澪に、分岐で待つよう伝えた。録音を止めて、今のホームの声を迎えにいこう。"},
    {Toko, "澪さん、次の声は運転席で聞いて。受信器は私が引き取る。あの翼が黙れば、汀の声が入る。"},
};
inline constexpr DialogueLine buoyWatch[] {
    {Migiwa, "『浮標』の汀。黄色いクレーンの真下、梯子に一人いる。あと一段で靴が水につく。"},
    {Nagi, "見えた。私が上で灯りを当てる。その艇、梯子まで入れる？",
        "梯子の子、片手しか使えてない。私の翼の灯りで足元を照らすよ。",
        "一人分の呼笛、拾った。灯りをそっちに振る。汀さん、艇を入れられる？"},
    {Migiwa, "艇は二人乗り。席はあるよ。ただ、この網が病棟の酸素管を噛んでる。"},
    {Nagi, "管は引っ張れないね。汀さん、艇でかばえる？　留め金はこっちで外す。",
        "その子、梯子を握り直した。汀、艇を寄せて。私が網を外すよ。",
        "汀さん、管を艇の陰へ。留め金は見えてるよ。凪、梯子の人を見てて。"},
    {Migiwa, "管を艇の腹で覆った。留め金が外れれば、あの人の手に届く。お願い！"},
};
inline constexpr DialogueLine buoyGate[] {
    buoyWatch[0],
    {Nagi, "さっき榊さんと話せた。夜明けに西の職員ホームへ出るって。この人は今すぐ引き上げよう。",
        "榊さんの迎えは夜明け、場所は西。いま艇に乗せるのは梯子の子だね。",
        "地下の榊さんからは返事が来た。いまの呼笛は別の人。梯子の上だよ。"},
    buoyWatch[2], buoyWatch[3],
    {Migiwa, "艇を寄せた。管は私が守る。網が外れたら、この手であの人を乗せるよ！"},
};
inline constexpr DialogueLine waxArchive[] {
    {Suzuri, "『封蝋』の硯だ。手動盤を開ける前に聞きたい。この『避難完了』、誰が書いた？"},
    {Nagi, "律の字だ。けど、いま窓の向こうにいるのは、あのあと乗った夜勤班だよ。",
        "夜勤の人を乗せた車両が下で待ってるよ。律さん、その紙には何て書いたの？",
        "伊織さんの放送は堤防駅に着いた時のもの。夜勤班が乗ったのはそのあとです。"},
    {Ritsu, "私です。『夜勤班は別便で退避』。そう書いて列車を出した。その迎えが水没した。"},
    {Suzuri, "前の行を消すなよ。私は一度、時刻を消された家族に、待つ便を教えてやれなかった。"},
    {Ritsu, "名前は残します。その下に今の時刻と、『救援車未着。七両目に夜勤班を収容』。律。"},
    {Suzuri, "確かに預かった。封を割ると外側の装甲が撃つ。私が原簿を引き抜く。砲の付いた殻をはがしてくれ。"},
};
inline constexpr DialogueLine waxVoices[] {
    waxArchive[0],
    {Nagi, "七両目の沿線電話、朝の迎えにも使えるよ。まず原簿に、いま乗ってる人のことを書いて。",
        "七両目には澪の電話がある。あとで一人ぶんでも迎えに戻れる。律さん、いまの便から記録しよう。",
        "澪が沿線電話を直して、こっちの呼出符号も登録した。七両目が走ってる時刻も記録に残せる。"},
    waxArchive[2], waxArchive[3], waxArchive[4],
    {Suzuri, "沿線電話の呼出先も書き添えた。原簿はこちらで守る。砲がついた外殻だけ、頼む。"},
};
inline constexpr DialogueLine waxGate[] {
    waxArchive[0],
    {Nagi, "律の字だよ。夜勤班は七両目に乗った。榊さんだけ地下に残る。水門が閉まるまで。",
        "七両目には夜勤班。榊さんは明け方に西へ出る。律さん、あの人の行だけ空けて。",
        "管を叩く音が二度。そのあと榊さんが『朝、西の職員ホーム』って。原簿にも残して。"},
    waxArchive[2], waxArchive[3], waxArchive[4],
    {Suzuri, "西の職員ホーム、当直一人。そこは迎えに行く人に渡そう。原簿を抜く、外殻を撃て。"},
};
inline constexpr DialogueLine waxBoth[] {
    waxArchive[0],
    {Nagi, "七両目に夜勤班が乗ったよ。夜明けには沿線電話で呼び戻せる。榊さんが待つ西の職員ホームへ。",
        "帰り道が決まったよ。西に榊さん、迎えは澪の電話で頼める。今の七両目を先に通そう。",
        "夜勤班は車内。西の職員ホームには明け方に榊さん。沿線電話の呼出符号も私が控えた。"},
    waxArchive[2], waxArchive[3], waxArchive[4],
    {Suzuri, "迎えの場所と電話の符号、同じ頁に残した。さあ、この原簿を抜く。封鎖装甲の砲を頼む。"},
};

inline constexpr DialogueLine oldQuarter[] {
    {Hasegawa, "『番犬』の長谷川だ。甲斐は赤で止まった。だが高架から保線車が下ってくる。向こうはブレーキが利かん。"},
    {Nagi, "甲斐さんが、荷扱い線なら一両入るって。赤の向こうの転轍機、私が先に切り替える。",
        "あの脇線、昔そこで荷を降ろしたよ。一両なら収まる。私が先に転轍機へ行く。",
        "甲斐さんから「脇線なら一両入る」。聞こえた。切り替えたらすぐ合図する。"},
    {Ritsu, "七両目を通したい。救援車は旧道で水没した。水位が白線に届けば、鉄道水門も下りる。"},
    {Hasegawa, "間に合わずに保線車が脇へ入ってみろ。あの短い線の先は車止めだ。俺が本線で受け止める。"},
    {Nagi, "番犬の固定腕を外す。七両目が脇線に入ったら、本線に戻すのは長谷川さんに頼みたい。",
        "固定腕を外して脇線を開けるよ。七両目が収まったら、本線は長谷川さんに任せる。",
        "私が固定腕を外す。長谷川さん、七両目が入りきった合図で、本線に戻して。"},
    {Hasegawa, "固定腕に手を出すなら止めるぞ。保線車の運転席にも一人いる。俺にはそいつの顔が見えてる。"},
};
inline constexpr DialogueLine viaduct[] {
    {Tsubame, "『渡り鴉』の燕。弦は橋脚に降りた。切れた架線の下に、うちの班がまだ三人いる。"},
    {Nagi, "七両目の電池じゃ、次の上りは越せない。給電盤の前まで行かせて。そこで合図を待つから。",
        "あの上りはきついよ。電池が尽きる前に給電盤に着きたい。三人が降りるまで手は出さない。",
        "七両目から電池の警報。給電盤に寄らせて。弦さんの声を聞いてから電気を戻す。"},
    {Tsubame, "前も「作業終了」って無線が来た。電気を戻しかけたら、はしごに一人残ってたよ。"},
    {Iori, "弦が三人を下ろしに向かった。水位はまだ上がってる。迎撃機は今のうちに給電盤を確保してくれ。"},
    {Tsubame, "三人の靴が橋脚に着くまで、給電盤は私が守る。迎撃機、その先へ出たら撃つよ。"},
};
inline constexpr DialogueLine viaductVoices[] {
    viaduct[0],
    {Nagi, "澪から電話。七両目、坂の手前で電池が尽きそうだって。私が先に給電盤へ行く。",
        "澪に電話で聞いたよ。電池がもつのは坂の下まで。三人が降りたら私から列車に合図する。",
        "沿線電話に電池の警報が入った。給電盤まで行かせて。弦さんの合図を澪にもつなぐ。"},
    viaduct[2],
    {Iori, "甲斐に伝わった。迎撃機は給電盤を確保してくれ。澪には電話口で弦の合図を待ってもらう。"},
    {Tsubame, "その電話はつないでて。三人降りたら私から七両目に知らせる。それまでは、誰にもこの盤を渡さない。"},
};
inline constexpr DialogueLine relayDistrict[] {
    {Saku, "中継機『反響』の朔です。塔から離れてください。僕の翼を全部落としたら、病棟の電話まで切れます。"},
    {Nagi, "高架で列車が待ってる。変電所のどのホームなら乗れるか、現地の汀さんに聞きたい。",
        "朔、どこへ迎えを出せばいい？　甲斐さんは分岐で待ってる。汀さんに聞かせて。",
        "透子さんの録音がやんだ。今の変電所の声を拾いたい。朔、汀さんの回線はどれ？"},
    {Saku, "ひとつ聞いて。「もう一度、量をお願いします」……薬の量を聞き返してるんです。返事まで届けたい。"},
    {Ritsu, "朔、屋上の固定アンテナは使える？　病棟の通話をそっちへ移せば、翼を外せる。"},
    {Nagi, "向こうの先生が答えたら、そのまま屋上につないで。病棟の声は切らずに、翼を止めよう。",
        "屋上に声を預けよう。私は飛んでくる翼を引き受ける。朔は通話についていて。",
        "通話の続きを屋上で拾って。朔、その声が通ったら送信翼を切り離して。"},
    {Saku, "よし、屋上から返事が来た。翼を切り離します。自動迎撃が動くよ。翼を止めたら、汀さんを呼びます。"},
};
inline constexpr DialogueLine relayVoices[] {
    relayDistrict[0],
    {Nagi, "沿線電話の先で澪も待ってる。誰かがホームで呼んでるんだ。甲斐さんにその声を渡したい。",
        "列車には私から電話できる。足りないのは現地の声だけ。朔、汀さんを呼んでくれる？",
        "澪との電話は別の回線で通ってる。汀さんの声が届けば、列車へそのまま返せるよ。"},
    relayDistrict[2], relayDistrict[3], relayDistrict[4],
    {Saku, "屋上で病棟の声を確認。澪さん、受話器を運転席へ。翼を切り離すよ。迎撃を止めたら汀さんにつなぐ。"},
};
inline constexpr DialogueLine tideworks[] {
    {Tomoe, "『逆潮』の巴。汀の艇が着いたよ。あの人まで全員そろった。ところが見な、ホームの縁まで水だ。"},
    {Nagi, "これじゃ足を踏み外す。車両はもう来る。排水弁を開ければ、足元が見える？",
        "甲斐さんが戸を開けても、この深さじゃ人を渡せないね。巴、水はどこへ流せる？",
        "クレーンの下に全員いる。排水弁を開けると、水はどっちに抜けるの？"},
    {Tomoe, "この弁の先は病棟だ。あの一階に水は入れられない。……私の整備庫へ抜こう。"},
    {Iori, "榊所長は地下で排水を続ける。鉄道水門が閉まったら、上の退避室へ上がる手順だ。"},
    {Nagi, "整備庫って、銘板に二人の名前があるところ？　あのポンプ、丸ごと水につかるよ。"},
    {Tomoe, "父と据えたポンプだよ。……いい。私が翼で水を受ける。整備庫に向いた『逆潮』の装甲弁を割って！"},
};
inline constexpr DialogueLine tideworksVoices[] {
    tideworks[0], tideworks[1], tideworks[2],
    {Iori, "七両目はクレーンの手前。朝の迎えに使う電話は澪が預かってる。榊所長は地下で排水を続ける。"},
    tideworks[4],
    {Tomoe, "あれを据えたのは父と私だ。私が決める。整備庫側の装甲弁を割って。甲斐さんには戸を開けてって！"},
};
inline constexpr DialogueLine tideworksGate[] {
    tideworks[0], tideworks[1], tideworks[2],
    {Iori, "榊所長から返事を取れた。地下の排水は水門が閉まるまで続く。夜が明けたら西へ迎えに行ける。"},
    tideworks[4],
    {Tomoe, "父と私で据えたんだ。もう十分働いたよ。榊さんが排水してるうちに、整備庫側の装甲弁を割って！"},
};
inline constexpr DialogueLine tideworksBoth[] {
    tideworks[0], tideworks[1], tideworks[2],
    {Iori, "西で榊所長を拾う朝の便は、沿線電話で呼べる。今はホームで待ってる夜勤班を乗せよう。"},
    tideworks[4],
    {Tomoe, "父と据えたポンプだ。朝の迎えまで決まったんなら、ここで使い切るよ。整備庫へ向いた弁を割って！"},
};
inline constexpr DialogueLine cathedral[] {
    {Haruna, "『センチネル』の榛名です。七両目は見えています。巴が止めた鉄道水門を、私が聖堂の接点で下ろします。"},
    {Nagi, "水はまだ赤線に届いてない。あの一両がくぐる間、接点から離れて。",
        "夜勤の人たち、手すりを握ったまま待ってるよ。一両が通るまで、そこへ降りないで。",
        "七両目は水門の手前で停車。榛名さん、接点に着く前に甲斐さんを走らせたい。"},
    {Haruna, "前に扉が片側だけ噛んだ。白で下ろして、閉じきったのは赤。病棟の一階まで、あと一段だった。"},
    {Nagi, "赤に触れたら私が「閉めて」って言う。最後尾がまだ向こうにいても。私が見るよ。"},
    {Haruna, "窓の中の顔が見えるところで、それを言える？　……私は白線で閉める。降下します。"},
};
inline constexpr DialogueLine cathedralVoices[] {
    cathedral[0],
    {Nagi, "澪が、明け方にもこの一両を呼べるようにしてくれた。まずは乗ってる人たちを帰したい。",
        "あの一両には、もう一度迎えの仕事がある。夜勤の人たちが通るまで、接点を空けてほしい。",
        "七両目の呼出符号、朝の迎えのために控えてある。まず堤防駅に帰そう。いまだけ待って。"},
    cathedral[2], cathedral[3],
    {Haruna, "その電話から「まだ閉めないで」って聞こえても？　……私は白線で閉める。"},
};
inline constexpr DialogueLine cathedralGate[] {
    cathedral[0],
    {Nagi, "車内に夜勤班がいる。榊さんが一人残って排水してる。あと一両ぶんだけ待って。",
        "所長さんは私たちに迎えを頼んだよ。朝まで待たせる分、今の一両は帰したい。",
        "地下から榊さんの声を聞いた。ポンプはまだ動く。七両目が通る間だけ待って。"},
    cathedral[2], cathedral[3],
    {Haruna, "地下の榊さんも、その赤線に命を預けてるのよ。私には使い切れない。……そこを通して。"},
};
inline constexpr DialogueLine cathedralBoth[] {
    cathedral[0],
    {Nagi, "車内から澪の声。地下からは榊さんの声。両方聞いたよ。まずこの一両を帰したい。",
        "西の職員ホームに朝の迎えを出すよ。そのためにも、この七両目を堤防駅へ帰したい。",
        "夜明けに榊さんが待つ場所も、列車を呼ぶ電話もある。今はその七両目を通して。"},
    cathedral[2], cathedral[3],
    {Haruna, "私だって朝の迎えを見たいわ。でも水が来てからじゃ、病棟のベッドは運べない。ここで閉める。"},
};

// At dawn the signed closing time belongs to every route. The two independent
// calls determine who knows where to go and whether the carriage can be summoned.
inline constexpr DialogueLine epilogue[] {
    {Ritsu, "夜勤班を乗せた七両目、堤防駅に着いたよ。榛名から原簿が返ってきた。"},
    {Nagi, "水門を閉めた時刻、書き直してある。最後の署名は……榛名さんだ。"},
    {Iori, "夜が明けた。水位は白線の下。鉄道水門が上がるよ。"},
    {Nagi, "甲斐さん、沿線電話、まだ鳴る？　西の職員ホームに一人。迎えをお願い。"},
    {Ritsu, "甲斐さん、もう行き先の札を裏返してる。杏、切符鋏を持って乗るんだよ。"},
};
inline constexpr DialogueLine epilogueRollCall[] {
    epilogue[0], epilogue[1],
    {Ritsu, "杏、鉛筆をもう一本。夜勤の人、降りた順に名前を。……榊所長の行は空けておくね。"},
    {Nagi, "明るくなった。職員口は二つ。私が東から回る。", "凪、東へ降りよう。西へ抜ける道は私が知ってる。",
        "東へ降りるよ。凪、私が西の呼び出しも聞いてる。"},
};
inline constexpr DialogueLine epilogueVoices[] {
    epilogue[0], epilogue[1],
    {Iori, "澪の電話、夜勤の子が借りてる。『所長、こっちに毛布ありますから』……何度も呼んでる。"},
    {Nagi, "東と西、どっちから出るか分からない。甲斐さんは駅で待って。職員口は私たちが回るよ。"},
};
inline constexpr DialogueLine epilogueGate[] {
    epilogue[0], epilogue[1],
    {Iori, "西の職員ホーム、階段が水から出た。所長が待つって言ってた場所だ。着陸できるよ。"},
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
};

} // namespace dialogue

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
        return {Speaker::Kohaku, "七両目の頭が入った。凪、お尻が抜けるまで見てて！"};
    if (index == 2 && pilot == Pilot::Shion)
        return {Speaker::Shion, "車輪の音が扉の下から返った。凪、最後尾を見て！"};
    return story.gateLink ? dialogue::bossLines[index] : dialogue::bossWithoutGate[index];
}

struct StoryEnding {
    std::string_view title, first, second;
};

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
