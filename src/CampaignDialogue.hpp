#pragma once

#include "StoryState.hpp"
#include "Language.hpp"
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
    struct Translation {
        std::string_view text{}, kohaku{}, shion{};
    } english{};

    constexpr DialogueLine in(Language lang) const {
        if(lang==Language::Japanese) return *this;
        return {speaker,english.text,english.kohaku,english.shion,soundsFloodSiren};
    }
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

inline constexpr std::string_view speakerName(Speaker speaker,Language lang=Language::Japanese) {
    if(lang==Language::English) {
        constexpr std::string_view names[]{
            "Nagi","Captain Ritsu","Control / Iori","Kohaku","Shion","Hasegawa","Tsubame",
            "Saku","Tomoe","Haruna","Anzu","Gen","Toko","Migiwa","Suzuri","Rikka","Sae"
        };
        return names[static_cast<unsigned>(speaker)];
    }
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

// Keep each translation beside the original line. Branches and cues refer
// to the same entry in either language, including the relief pilot replies.
inline constexpr DialogueLine say(Speaker who,Phrase main,Phrase kohaku={},Phrase shion={},bool siren=false) {
    return {who,main.ja,kohaku.ja,shion.ja,siren,{main.en,kohaku.en,shion.en}};
}

inline constexpr DialogueLine prologue[] {
    say(Nagi,
        {"「零番街、避難完了」。堤防駅で最後に降りた女の子が、片手を高く上げた。私も手袋を脱いで、手を振った。",
         "“District Zero evacuation complete.” The last girl off the train at Levee Station raised her hand. I pulled off a glove and waved back."}),
    say(Nagi,
        {"違った。あの子は、列車の最後尾を指さしてた。赤い灯が消えて、白い灯が二つ。七両目だけが、いま来た線路を戻っていく。",
         "She was pointing. The red lights at the tail of the train had gone out. Two white lights came on. Car Seven was heading back alone."}),
    say(Nagi,
        {"「甲斐さん、まだ誰か降りてない？」運転士の返事は、いつもの車内放送みたいにのんびりしていた。",
         "“Kai, did we leave somebody on board?” The driver sounded as easy as if he were announcing the next stop."}),
    say(Nagi,
        {"「みんな降りたよ。これから乗る人がいる」",
         "“Everybody got off. We’ve still got people to pick up.”"}),
    say(Nagi,
        {"病棟を水から守るため、変電所でポンプを回し続けた夜勤班。迎えの車が水につかった。もう、線路しかない。",
         "The night crew had stayed at the substation to keep the hospital pumps running. Their van was flooded out. Only the railway was left."}),
    say(Nagi,
        {"行きにくぐれる鉄道水門も、潮が上がれば閉じる。夜勤班を乗せて、もう一度あそこをくぐるまでが、甲斐さんの仕事だ。",
         "The rail gate would be open on the way out. The tide would close it soon. Kai had to bring the whole night crew back through first."}),
    say(Nagi,
        {"そして「避難完了」は、街を封鎖する合図でもある。駅を離れた七両目の灯りに、無人機が一斉に向き直った。",
         "And “evacuation complete” was also the order to seal the district. Every drone in the sky turned toward the lights of Car Seven."}),
    say(Nagi,
        {"赤い光が、雨のように降りだした。子どもの頃、窓から見ていたあの電子雨。今夜は、私のほうへ降らせる。",
         "Red light began to fall like rain. The electronic rain I used to watch from my window as a kid. Tonight I’d make it fall on me."}),
    say(Nagi,
        {"私は手袋をはめ直して、翼の灯りを全部つけた。「甲斐さん、上を見て。私のほうが、よく目立つでしょ」",
         "I pulled my glove back on and lit up both wings. “Look up, Kai. Who do you think they’ll see first?”"},
        {"前の席で琥珀が翼の灯りをつけた。私は無線を取る。「甲斐さん、上を見て。今夜の配達、私たちも手伝うよ」",
         "Kohaku lit up both wings in front of me. I keyed the radio. “Look up, Kai. You’ve got two more couriers on the night shift.”"},
        {"紫苑が翼の灯りをつけた。後席の私の耳に運転席の音が届く。「甲斐さん、聞こえる？　私たちが上を飛ぶよ」",
         "Shion lit up the wings. From the back seat I could hear the hum of the cab. “Kai, do you copy? We’ll fly right over you.”"}),
};

inline constexpr DialogueLine ticketBarrier[] {
    say(Anzu,
        {"『切符鋏』の杏です。甲斐さん、ちょっと待って。窓際のその切符、さっきの子が取りに戻るかも。",
         "Anzu here in Clipper. Just a moment, Kai. The little girl might come back for that ticket by the window."}),
    say(Nagi,
        {"伊織さんの娘さんが置いていったの。「これから乗る人、切符持ってないでしょ」って。",
         "Iori's daughter left it there on purpose. “I bet the next person on board doesn't have a ticket.”"},
        {"伊織さんの娘さんからの預かり物だよ。届け先は、変電所でこれから乗る人。",
         "A delivery from Iori's little girl. It's for whoever gets on at the substation."},
        {"駅を出る前に声を拾ったよ。伊織さんの娘さんが「次に乗る人の分」って。",
         "I picked up a voice just before we left. Iori's daughter. “It's for the next passenger.”"}),
    say(Anzu,
        {"……私が売った往復券だ。行きにひとつ、帰りにひとつ、穴を開けるの。まだひとつしか開いてないね。",
         "I sold her that return ticket. One punch on the way out, one on the way back. There’s only one hole in it."}),
    say(Nagi,
        {"杏さん、踏切にまだ傘がひとつ。あの人、レールの手前で足が止まってる。",
         "Anzu, one umbrella left at the crossing. They've stopped just short of the rails."}),
    say(Anzu,
        {"停電で踏切の段差が見えないんだ。ほら、私の灯りを靴の先に当てると……一歩。もう一歩。",
         "The power’s out. They can’t see the step down to the tracks. Watch when I shine my light just ahead of those shoes. One step. Another one."}),
    say(Iori,
        {"七両目、停止。杏、封鎖機がそっちの灯りに反応した！",
         "Seven’s stopped. Anzu, a blockade drone has locked on to your light!"}),
    say(Nagi,
        {"杏さん、灯りはそのまま！　鋏であいつをつかめる？　こっちに向けて。",
         "Keep that light on, Anzu! Can you catch the drone in your clippers? Turn it up my way."},
        {"杏、傘の人がまだ歩いてる。灯りは消せない。そいつを挟んで、こっちに向けて！",
         "Anzu, that umbrella’s still moving. Keep the light on. Catch that thing and swing it up my way!"},
        {"杏さん、足音、まだ続いてる。灯りを消さないで。封鎖機をつかんで、私のほうへ！",
         "I can still hear footsteps, Anzu. Keep your light on. Grab that drone and turn it my way!"}),
    say(Anzu,
        {"つかんだ！　もう鋏が開かない。……鋏ごと撃ち落として。足元を照らす灯りは、ちゃんと残るから！",
         "Got it! The jaws won’t open. Take the clippers off with it. I’ll still have my light for the crossing!"}),
};
inline constexpr DialogueLine wireSurvey[] {
    say(Gen,
        {"架線検測機『綱渡り』の弦だ。甲斐、速度そのまま！　切れた架線の片っぽは俺、もう片っぽはお前の屋根に引っかかった。",
         "Gen here in Highwire. Hold your speed, Kai! I caught one end of that broken wire. Your roof caught the other."}),
    say(Nagi,
        {"弦さん、そこで巻いたら屋根が裂ける。甲斐さんには運転席から見えないよ。",
         "Gen, you'll tear the roof open if you reel it in. Kai can't see it from the cab."},
        {"屋根板がめくれかけてる。弦さん、まだ巻かないで。横から見るよ。",
         "The roof's starting to peel back. Hold off on the winch, Gen. I'll get alongside."},
        {"車輪がひとつ継ぎ目を越すたびに、線が張ってる。巻き取りを止めて。",
         "Every wheel I hear go over a joint pulls that wire tighter. Stop the winch."}),
    say(Gen,
        {"巻き取りは止めた。……おい、今度は俺が引っ張られてるぞ。下、見たくないんだよ、俺は。",
         "Winch is off. Hang on. Now it’s pulling me. I really don’t want to look down."}),
    say(Nagi,
        {"弦さん、私の翼を見て。一緒に橋の外まで行こう。屋根から離れたら、その線を放せる？",
         "Look at my wing, Gen. Come out over the side with me. Can you let go once the wire’s off the roof?"}),
    say(Gen,
        {"爪は焼きついた。腕ごと外すんだ。封鎖中の検測機は、寄ってくる機体を勝手に追い払う。気をつけろ。",
         "The claw’s fused. Take the whole arm off. During lockdown, Highwire fires at anything that gets close. Careful."}),
    say(Nagi,
        {"こっちに引きつける。下にいる人は？　外した腕が、誰かの上に落ちたら困る。",
         "I’ll draw them. Who’s down there? I need to know where that arm will land."},
        {"腕ごと外すよ。落とす先は？　橋の下、保線の人たちがいたはずだよ。",
         "I'll knock the whole arm loose. Where can we drop it? I saw a maintenance crew under the bridge."},
        {"凪、屋根を見てて。弦さん、線をどっちに落とせば下の人に当たらない？",
         "Nagi, watch the roof. Gen, which side can we drop it on without hitting anyone?"}),
    say(Gen,
        {"三人とも橋脚の内側。外は空きだ。よし、屋根を越えた。腕を落としてくれ！　……俺は、あの三人を迎えに降りる。",
         "All three are inside the piers. Outside’s clear. We’re past the roof. Take the arm! I’ll go down and get those three."}),
};
inline constexpr DialogueLine wireVoices[] {
    wireSurvey[0],
    say(Nagi,
        {"澪が沿線電話で聞いてる。屋根を擦る音が後ろに動いたって。今なら線を外せるよ。",
         "Mio's on the track phone. She heard the scraping move toward the back. Now's our chance to get it free."},
        {"澪、電話をそのままに。弦さん、屋根を擦る音がすぐそこまで来たよ。",
         "Stay on the line, Mio. Gen, that scraping sound's almost level with you."},
        {"澪の受話器を聞いて。今の長い音、屋根を擦ってる。巻かずに横へ振れる？",
         "Listen on Mio's line. That long scrape was the roof. Can you swing the wire out without using the winch?"}),
    wireSurvey[2], wireSurvey[3], wireSurvey[4], wireSurvey[5],
    say(Gen,
        {"三人とも橋脚の内側だ。……澪、擦る音は？　やんだか。よし、外へ振ったぞ。腕を頼む！",
         "All three are inside the piers. Mio, still scraping? It stopped? Good. I’ve swung it clear. Take the arm!"}),
};
inline constexpr DialogueLine tuningRoom[] {
    say(Toko,
        {"『音叉』の透子です。塔の放送、聞こえました？　「東口は水没。列車は西へ」。……いまの、私の声です。",
         "Toko on Tuning Fork. Did you catch that broadcast? “East entrance flooded. Send the train west.” That was my voice."}),
    say(Nagi,
        {"うん。甲斐さんはまだ高架の分岐にいるよ。西へ入ってって伝えていいの？",
         "Yes. Kai's still at the junction on the viaduct. Should I tell him to take the west track?"},
        {"西に車両を入れたら、すぐには戻せないよ。透子さん、それ、いつの案内？",
         "Once he's on the west track, he can't just back out. Toko, when did that message go out?"},
        {"二度とも「西へ」のあとで同じ息を吸った。透子さん、これ、いつの声？",
         "Twice now, the exact same breath after “west side.” Toko, how old is that voice?"}),
    say(Toko,
        {"昨日の録音です。そのとき、西のホームはまだ乾いてた。いまもそうか、私には分からない。",
         "I recorded it yesterday. The west platform was dry then. I don’t know if it still is."}),
    say(Nagi,
        {"その後ろで誰か「こちら」って言ったよ。……また「東口は水没」に戻っちゃった。",
         "Somebody said “This is...” behind you. There, it's back to “East entrance flooded” again."}),
    say(Toko,
        {"汀だ。変電所まで艇で見に行ってくれたのに、私の録音が繰り返すたび、あの子の声が途切れる。",
         "Migiwa. She took a boat all the way to the substation to check. Every time my recording starts over, it cuts her off."}),
    say(Nagi,
        {"毎回、最後まで流してたんだね。誰かが聞いてると思って？",
         "You let the message play all the way through, every time. In case someone was listening?"}),
    say(Toko,
        {"一度、霧の晩にね。帰ってきた船の人が「二度目まで聞こえなかった。三度目で港が分かった」って。私、今も三度目を待ってる。",
         "One foggy night a sailor came home and told me he only found the harbor on the third call. I keep waiting to make that third call."}),
    say(Nagi,
        {"今度は私たちが聞く番だよ。現地の汀さんに、どのホームへ迎えを出せばいいか聞こう。",
         "It's our turn to listen. Let's ask Migiwa which platform the train should go to. She's out there."}),
    say(Toko,
        {"……受信器だけ抱えて離れます。飛び続けるのは私の声を撃ち返す翼。お願い、今度は、あの子の声を最後まで。",
         "I’m taking the receiver clear. My wings will keep firing my own voice back at you. Please. Let me hear the end of her sentence."}),
};
inline constexpr DialogueLine tuningVoices[] {
    tuningRoom[0],
    say(Nagi,
        {"澪にも沿線電話で聞いてもらった。西って言うたび、同じところで息を吸ってるね。",
         "I had Mio listen over the track phone too. Your breath comes at the same spot every time you say “west.”"},
        {"澪から電話。「西へ」の声が、後ろの咳までそっくりだって。いつの案内？",
         "Mio just called. Even the cough behind “west side” sounds the same. When was that recorded?"},
        {"澪の受話器を片耳に、塔の音をもう片耳に入れた。息継ぎまで重なる。これ、録音でしょう。",
         "Mio's line in one ear, the tower in the other. Even the breaths line up. That's a recording, isn't it?"}),
    tuningRoom[2], tuningRoom[3], tuningRoom[4], tuningRoom[5], tuningRoom[6],
    say(Nagi,
        {"澪、甲斐さんに分岐で待ってって伝えて。現地の汀さんに聞いてから、迎えのホームを決めよう。",
         "Mio, tell Kai to hold at the junction. Let's hear from Migiwa before we pick a platform."}),
    say(Toko,
        {"澪さん、受話器を甲斐さんに。私は受信器を抱えて離れます。声を撃ち返す翼を止めて。汀の続きを聞きたい。",
         "Mio, put Kai on. I’m taking the receiver clear. Stop the wings firing my voice back. I want to hear the rest of Migiwa’s call."}),
};
inline constexpr DialogueLine buoyWatch[] {
    say(Migiwa,
        {"『浮標』の汀。中央ホームの黄色いクレーン、見える？　夜勤の子が一人、下の梯子に残ってる。",
         "Migiwa on Buoy. See the yellow crane on the center platform? Someone from the night crew's still on the ladder below it."}),
    say(Nagi,
        {"見えた。あと一段で靴が水につく。私が上で照らすから、艇を寄せられる？",
         "Got them. One more rung and their shoes are in the water. I'll light it from above. Can you get closer?"},
        {"梯子の子、片手しか使えてない。私の翼の灯りで足元を照らすよ。",
         "They've only got one good hand on the ladder. I'll put my wing lights on their feet."},
        {"一人分の呼笛、拾った。灯りをそっちに振る。汀さん、艇を入れられる？",
         "I hear a single whistle. Swinging my light that way. Migiwa, can you get the boat in?"}),
    say(Migiwa,
        {"私の隣の席は空けてある。でも、波で流れてきた網が邪魔でね。艇をあと少し寄せられない。",
         "I've kept the seat beside me free. There's a net washed up against us. I can't get that last little bit closer."}),
    say(Nagi,
        {"網の端に白い管が絡んでる。汀さん、いま網を引いたら、管の継ぎ目も動いたよ。",
         "There's a white pipe caught in the net. Migiwa, when you pulled just now, the joint moved too."}),
    say(Migiwa,
        {"うん、手を離した。あの管、病棟に酸素を送ってる。抜けたら、こっちからはつなぎ直せない。",
         "I saw. I've let go. That pipe carries oxygen to the ward. If it comes loose, I can't reconnect it from here."}),
    say(Nagi,
        {"管は引っ張れないね。汀さん、艇でかばえる？　留め金はこっちで外す。",
         "We can't pull on that pipe. Can you shield it with the boat? I'll get the fastener loose."},
        {"その子、梯子を握り直した。汀、艇を寄せて。私が網を外すよ。",
         "They've got a fresh grip on the ladder. Bring her in, Migiwa. I'll clear the net."},
        {"汀さん、管を艇の陰へ。留め金は見えてるよ。凪、梯子の人を見てて。",
         "Migiwa, shelter the pipe behind your hull. I see the fastener. Nagi, keep an eye on the ladder."}),
    say(Migiwa,
        {"管を艇の腹でかばったよ。網さえ外れたら、あの子の手まで届く。お願い！",
         "The hull's covering the pipe. Get the net off and I can reach their hand. Please!"}),
};
inline constexpr DialogueLine buoyGate[] {
    buoyWatch[0],
    say(Nagi,
        {"さっき榊さんと話せた。夜明けに西の職員ホームへ出るって。この人は今すぐ引き上げよう。",
         "I spoke to Sakaki. They'll be at the west staff platform at dawn. Let's get this one out of the water now."},
        {"榊さんの迎えは夜明け、場所は西。いま艇に乗せるのは梯子の子だね。",
         "Sakaki's pickup is at dawn on the west side. Right now we've got somebody on a ladder to haul aboard."},
        {"地下の榊さんからは返事が来た。いまの呼笛は別の人。梯子の上だよ。",
         "Sakaki answered from underground. That whistle belongs to someone else, up on the ladder."}),
    buoyWatch[2], buoyWatch[3], buoyWatch[4], buoyWatch[5],
    say(Migiwa,
        {"所長の迎えは朝だね。今はこの子。管は艇の腹に入ったよ。網を外して、私が手を取る！",
         "We'll get the chief in the morning. This one's first. The pipe's safe under my hull. Free the net and I'll take their hand!"}),
};
inline constexpr DialogueLine waxArchive[] {
    say(Suzuri,
        {"『封蝋』の硯だ。ここは聖堂だぞ。あんたたち、七両目についてたんじゃなかったのか？",
         "Suzuri on Wax Seal. You're at the Cathedral. Weren't you supposed to be escorting Car Seven?"}),
    say(Nagi,
        {"七両目は水門の手前。夜勤班が乗ってる。ここへ来たのは私たちだけだよ。",
         "Seven's at the gate with the night crew aboard. We're the only ones who came ahead."},
        {"甲斐さんには水門の前で待ってもらった。こっちは榛名機を追って聖堂まで来たの。",
         "Kai's waiting at the gate. We followed Haruna's ship all the way to the Cathedral."},
        {"七両目は水門で停車中。甲斐さんの無線はそこから聞こえる。飛んできたのは私たちだけ。",
         "Seven's stopped at the gate. That's where Kai's signal is coming from. Only our ship came through."}),
    say(Iori,
        {"榛名機が聖堂の屋上に着けば、ここから扉を下ろせる。それで迎撃機に先行してもらった。",
         "Once Haruna lands on the Cathedral roof, she can close the gate from here. I sent our interceptor ahead."}),
    say(Suzuri,
        {"なら、現地の巴も扉を動かせるよう、手動盤を開けておこう。律さん、この原簿を見てくれ。",
         "Then let's open the manual station so Tomoe can work the gate on site. Ritsu, look at this ledger."}),
    say(Ritsu,
        {"『避難完了』。私が署名しました。夜勤班には別便が出ると聞いて、住民の列車を先に出した。",
         "“Evacuation complete.” That's my signature. I sent the residents' train ahead. They told me a van was coming for the night crew."}),
    say(Suzuri,
        {"その車は来なかった。……時刻を消したせいで、家族に待つ駅を教えてやれなかったことがあってね。",
         "The van never came. I once erased a departure time. When the family came asking, I couldn't tell them which station to wait at."}),
    say(Ritsu,
        {"最初の署名は残してください。その下に『救援車未着。夜勤班は七両目で堤防駅へ』。時刻と署名を送ります。",
         "Leave my signature. Add this below it. “Van failed to arrive. Night crew on Seven for Levee Station.” I'll send the time and sign again."}),
    say(Suzuri,
        {"届いた。これなら朝、家族に行き先を教えてやれる。封を切るぞ。外側の無人砲が動く。",
         "Received. Now I can tell the families where to go in the morning. I'm breaking the seal. The outer guns will come online."}),
    say(Suzuri,
        {"手動盤は律さんに預ける。私は原簿を引き抜く。砲のついた殻をはがしてくれ。",
         "Ritsu, the manual station's yours. I'll pull the ledger clear. Peel that gun casing off for me."}),
};
inline constexpr DialogueLine waxVoices[] {
    waxArchive[0],
    say(Nagi,
        {"七両目は水門の前だよ。澪が車内で電話を取ってくれる。甲斐さんには、そこで待ってって伝えた。",
         "Seven's at the gate. Mio's taking calls on board. I told Kai to wait there."},
        {"七両目は水門で待ってる。澪が直した沿線電話、車内でちゃんと鳴るよ。",
         "Seven's waiting at the gate. We can hear the track phone ringing in the car. Mio fixed it."},
        {"澪の沿線電話は七両目にある。水門で待つように伝えた。迎撃機だけが先行してる。",
         "Mio's track phone is aboard Seven. I told them to wait at the gate. Only the interceptor went ahead."}),
    waxArchive[2], waxArchive[3], waxArchive[4], waxArchive[5], waxArchive[6], waxArchive[7],
    say(Suzuri,
        {"沿線電話の呼出先も書き添えた。原簿はこちらで守る。砲がついた外殻だけ、頼む。",
         "I've added the number for the track phone. I'll guard the ledger. Just get that outer casing off."}),
};
inline constexpr DialogueLine waxGate[] {
    waxArchive[0],
    say(Nagi,
        {"七両目は水門の前。乗ってないのは地下の榊さん一人。朝、西の職員ホームへ迎えに行く。",
         "Seven's at the gate. Only Sakaki's still below ground. We'll meet them on the west staff platform at dawn."},
        {"夜勤の人たちは水門で足止め。所長さんだけ、朝になったら西へ迎えに行く約束だよ。",
         "The night crew's stuck at the gate. We've promised the chief a ride from the west side in the morning."},
        {"列車は水門で待機。地下から榊さんが『朝、西の職員ホーム』って。そこは私たちが迎えに行く。",
         "Train holding at the gate. Sakaki called from below. “West staff platform at dawn.” We'll make that pickup."}),
    waxArchive[2], waxArchive[3], waxArchive[4], waxArchive[5], waxArchive[6], waxArchive[7],
    say(Suzuri,
        {"西の職員ホーム、当直一人。そこは迎えに行く人に渡そう。原簿を抜く、外殻を撃て。",
         "West staff platform, one on duty. I'll pass that on to whoever's going. I'm taking the ledger out. Hit the casing."}),
};
inline constexpr DialogueLine waxBoth[] {
    waxArchive[0],
    say(Nagi,
        {"七両目は水門の前。夜明けには沿線電話で呼び戻せる。榊さんが待つ西の職員ホームへ。",
         "Seven's at the gate. At dawn we can call it back on the track phone. Sakaki will be waiting on the west staff platform."},
        {"水門の前で待ってもらってる。西に榊さん、迎えは澪の電話で頼める。今の七両目を先に通そう。",
         "Seven's waiting at the gate. We can use Mio's phone to arrange Sakaki's pickup out west. Let's get Seven through first."},
        {"水門で夜勤班が待ってる。この七両目を、明け方には電話で呼び戻せる。榊さんが待つ西のホームへ。",
         "The night crew's waiting at the gate. At dawn we can call Seven back for Sakaki, out on the west platform."}),
    waxArchive[2], waxArchive[3], waxArchive[4], waxArchive[5], waxArchive[6], waxArchive[7],
    say(Suzuri,
        {"迎えの場所と電話の符号、同じ頁に残した。さあ、この原簿を抜く。封鎖装甲の砲を頼む。",
         "Pickup point and call code, both on the same page. I'm pulling the ledger out. Take care of the guns on the armor."}),
};

inline constexpr DialogueLine oldQuarter[] {
    say(Hasegawa,
        {"『番犬』の長谷川だ。赤で止まれ！　この先は単線、向こうから保線車が下ってくる。あっちはブレーキが死んでる。",
         "Hasegawa on Hound. Hold at the red! Single track ahead. A maintenance car is coming down the grade. It’s lost its brakes."}),
    say(Nagi,
        {"止まったよ。横に古い荷扱い線があるね。甲斐さん、一両ならあそこに入れる？",
         "We’ve stopped. There’s an old freight siding just there. Kai, can we fit one car in it?"},
        {"あの脇線、昔そこで荷を降ろしたよ。一両なら収まる。私が先に転轍機へ行く。",
         "I used to unload cargo on that siding. One car will fit. I'll beat them to the switch."},
        {"甲斐さんから「脇線なら一両入る」。聞こえた。切り替えたらすぐ合図する。",
         "I heard Kai. “Room for one on the siding.” I'll signal the moment the switch is set."}),
    say(Hasegawa,
        {"入る。で、どっちを入れる。",
         "One car, yes. Which one?"}),
    say(Nagi,
        {"止まれるほう。七両目が脇に入ったら、すぐ本線に戻す。向こうはまっすぐ通れるよ。",
         "The one with brakes. Put Seven on the siding, then set the switch back. The other car goes straight through."}),
    say(Hasegawa,
        {"戻すのが一秒遅れたら、二両とも同じ線だ。……番犬の腕でレールを固定した。俺がここで受ける。",
         "One second late and both cars are on that siding. Hound’s arms have the switch pinned. I’ll take the impact here."}),
    say(Ritsu,
        {"保線車から無線。……「先生、そこをどいてください」。長谷川、何度もあんたを呼んでる。",
         "Radio from the maintenance car. “Please, sir. Get out of the way.” Hasegawa, he keeps calling for you."}),
    say(Nagi,
        {"私、さっき手を振られたと思って、合図を見落とした。今度は目を離さない。七両目の後ろを私が見る。",
         "A minute ago I mistook a signal for a wave. I won’t look away this time. I’ll watch Seven’s tail."},
        {"あの車止めに腰かけて、よく配達の順番を決めたよ。私なら、最後尾が収まるところまで見ていられる。",
         "I used to sit on that buffer and plan my deliveries. I know exactly where to watch for the last car."},
        {"最後の車輪が継ぎ目を渡る音、ここで拾える。甲斐さんにも聞こえるようにするよ。",
         "I can pick up the last wheel crossing the joint. I’ll put it on the channel so Kai can hear it too."}),
    say(Nagi,
        {"固定腕は私が外す。私が合図したら、長谷川さんが本線に戻して。……その子を、二人で迎えよう。",
         "I’ll free the switch. When I call it, set it back to the main line. Let’s be there to meet him. Both of us."}),
    say(Hasegawa,
        {"俺があいつに教えたんだ。赤で止まれ、人の命を賭けるなって。……腕に手を出すなら、俺が止める。",
         "I taught him myself. Stop at red. Never gamble with a life. Touch those arms and I’ll stop you."}),
};
inline constexpr DialogueLine viaduct[] {
    say(Tsubame,
        {"『渡り鴉』の燕。弦がはしごの下に着いた。まだ三人、切れた架線の下にいる。私が電気を切ってるうちに降ろすよ。",
         "Tsubame on Raven. Gen’s at the ladder. Three of my crew are still under the broken line. The power stays off till I get them down."}),
    say(Nagi,
        {"七両目の電池じゃ、次の上りは越せない。給電盤の前まで行かせて。そこで合図を待つから。",
         "Seven can't climb the next grade on battery power. Let me reach the power panel. I'll wait there for your signal."},
        {"あの上りはきついよ。電池が尽きる前に給電盤に着きたい。三人が降りるまで手は出さない。",
         "That's a steep climb. I need to get to the panel before the battery dies. I won't touch a thing till all three are down."},
        {"七両目から電池の警報。給電盤に寄らせて。弦さんの声を聞いてから電気を戻す。",
         "Low battery alarm on Seven. Let me through to the panel. I'll wait for Gen's voice before I restore power."}),
    say(Tsubame,
        {"上から、はしごの下まで見えるかい？　いちばん下の段、雨の日はよく滑るんだ。",
         "Can you see the foot of that ladder from up there? The last rung gets slick in the rain."}),
    say(Nagi,
        {"……橋に隠れて見えない。弦さん、下で数えて。一人ずつ、地面に両足がついたら。",
         "No. The bridge is in the way. Gen, count them down for us. Both feet on the ground, one at a time."}),
    say(Tsubame,
        {"前に「全員、降りました」って聞いて、私、スイッチに手をかけた。……その時、最後の段で、靴が一つ鳴ったよ。",
         "Once they told me everybody was down. I had my hand on the switch. Then I heard a boot on that last rung."}),
    say(Iori,
        {"坂の下で車輪が滑り始めた！　甲斐がブレーキをかけてる。それでも少しずつ下がってる。",
         "The wheels are slipping at the foot of the grade! Kai’s got the brakes on. Seven’s still sliding back."}),
    say(Nagi,
        {"翼の留め具だけ外す。三人目の声がしたらすぐ電気を戻せるように。燕、スイッチはあなたの手で。",
         "I’ll take out the wing locks so you can bring the power back the instant we hear three. The switch is yours, Tsubame."}),
    say(Tsubame,
        {"留め具を外せば、私以外でも電気を戻せる。……三人目が降りるまで、ここへは一機も通さないよ。",
         "With the locks off, anyone could switch the power on. Until I hear three, nobody gets past me."}),
};
inline constexpr DialogueLine viaductVoices[] {
    viaduct[0],
    say(Nagi,
        {"澪から電話。七両目、坂の手前で電池が尽きそうだって。私が先に給電盤へ行く。",
         "Mio called. Seven's barely got enough charge to reach the hill. I'll fly ahead to the panel."},
        {"澪に電話で聞いたよ。電池がもつのは坂の下まで。三人が降りたら私から列車に合図する。",
         "Mio says the battery will get them to the bottom of the hill. When all three are down, I'll signal the train."},
        {"沿線電話に電池の警報が入った。給電盤まで行かせて。弦さんの合図を澪にもつなぐ。",
         "Battery alarm on the track phone. Let me reach the panel. I'll patch Gen through to Mio."}),
    viaduct[2], viaduct[3], viaduct[4],
    say(Iori,
        {"澪、甲斐に受話器を！　ブレーキが効かない。後ろに滑ってる。弦が数える声を運転席まで通してくれ。",
         "Mio, get Kai the phone! The train’s slipping back on the brakes. Let him hear Gen counting."}),
    viaduct[6],
    say(Tsubame,
        {"電話は切らないで。私も三つ目を聞く。……それまでは渡り鴉が相手だよ。",
         "Keep the line open. I want to hear that third voice too. Until then, you’ll have to come through Raven."}),
};
inline constexpr DialogueLine relayDistrict[] {
    say(Saku,
        {"『反響』の朔です。塔を切らないで！　病棟の電話が一つ、まだ僕の翼を通ってる。",
         "Saku on Reverb. Don’t cut the tower! I’ve still got a call from the ward going through my wings."}),
    say(Nagi,
        {"高架で列車が待ってる。変電所のどのホームなら乗れるか、現地の汀さんに聞きたい。",
         "The train's waiting on the viaduct. We need to ask Migiwa which platform we can use at the substation."},
        {"朔、どこへ迎えを出せばいい？　甲斐さんは分岐で待ってる。汀さんに聞かせて。",
         "Saku, where do we send the train? Kai's at the junction. Let me talk to Migiwa."},
        {"透子さんの録音がやんだ。今の変電所の声を拾いたい。朔、汀さんの回線はどれ？",
         "Toko's recording stopped. I want to hear what's happening at the substation now. Saku, which line is Migiwa on?"}),
    say(Saku,
        {"しっ。……「先生、もう一度、ゆっくりお願いします」。看護師さんが鉛筆を探してる。",
         "Listen. “Doctor, could you say it again, slowly?” The nurse is looking for a pencil."}),
    say(Nagi,
        {"紙をめくる音がする。……私たちが割り込んだら、先生の返事が聞こえなくなる？",
         "I hear pages turning. If we break in now, will she lose the doctor’s reply?"}),
    say(Saku,
        {"ええ。ひとこと聞き逃したら、あの人、一晩中、受話器を置けない。",
         "Yes. Miss one word and she’ll be sitting with that phone to her ear all night."}),
    say(Ritsu,
        {"朔、病棟の屋上に、あなたが直したアンテナがある。そこから二人の声、拾えない？",
         "Saku, that antenna you fixed on the hospital roof. Could it carry both sides of the call?"}),
    say(Saku,
        {"つないでみます。……「はい、書けました」。先生の「お大事に」まで、ちゃんと聞こえた。",
         "Patching through. “Yes, I’ve got it written down.” I could even hear the doctor say “Take care.”"}),
    say(Nagi,
        {"そのアンテナ、お願いね。私たちは飛んでくる翼を引き受ける。",
         "Stay with that antenna. We’ll take care of the wings."},
        {"朔、そのまま受話器を持ってて。飛んでくる翼はこっちで引き受けるよ。",
         "Keep that phone to your ear, Saku. Leave the wings to us."},
        {"屋上でも同じ返事、私にも聞こえたよ。朔、その回線をつないだまま翼を切り離して。",
         "I heard her on the rooftop line too. Saku, keep it open and cut the wings loose."}),
    say(Saku,
        {"送信翼を切り離すと、最後の信号が何度も弾になって返ってきます。……その間に僕が、汀さんの声をつかまえる。",
         "When I shed the wings, they’ll keep firing the last signal back at you. I’ll use that time to pick up Migiwa."}),
};
inline constexpr DialogueLine relayVoices[] {
    relayDistrict[0],
    say(Nagi,
        {"沿線電話の先で澪も待ってる。誰かがホームで呼んでるんだ。甲斐さんにその声を渡したい。",
         "Mio's waiting on the track phone. Someone's calling from the platform. I want Kai to hear their voice."},
        {"列車には私から電話できる。足りないのは現地の声だけ。朔、汀さんを呼んでくれる？",
         "I can call the train. We just need someone on the ground. Saku, can you get Migiwa?"},
        {"澪との電話は別の回線で通ってる。汀さんの声が届けば、列車へそのまま返せるよ。",
         "Mio and I have a separate line. As soon as I get Migiwa, I can feed her voice straight to the train."}),
    relayDistrict[2], relayDistrict[3], relayDistrict[4], relayDistrict[5], relayDistrict[6], relayDistrict[7],
    say(Saku,
        {"澪さん、甲斐さんに受話器を。送信翼を切り離します。弾が何度返ってきても、僕はもう、この電話を切りません。",
         "Mio, put Kai on. I’m shedding the wings. No matter how many times they fire back, I’m keeping this line open."}),
};
inline constexpr DialogueLine tideworks[] {
    say(Tomoe,
        {"『逆潮』の巴だよ。汀が梯子の子を連れてきた。これで七両目に乗る夜勤班は、みんなそろった。",
         "Tomoe on Undertow. Migiwa brought in the kid from the ladder. That's everyone taking Seven tonight."}),
    say(Nagi,
        {"七両目が中央ホームに着いた。甲斐さんが戸を開けたのに、先頭の人が立ち止まったよ。どうしたの？",
         "Seven just pulled up to the center platform. Kai opened the doors, but the first person in line stopped. What's wrong?"},
        {"甲斐さんが手を伸ばしてるのに、誰も車両に渡れない。巴、そっちから足元が見える？",
         "Kai's got a hand out, but nobody's stepping across. Tomoe, can you see their feet?"},
        {"扉が開く音がした。……足音が続かない。巴さん、ホームで何が起きてるの？",
         "I heard the doors open. No footsteps. What's happening on the platform, Tomoe?"}),
    say(Tomoe,
        {"ホームの縁が水の下さ。見な、靴の先で探ってる。あと一歩なのに、どこに足を置いたらいいか見えないんだ。",
         "The edge is underwater. See them feeling for it with their toes? One step to go and they can't see where to put a foot."}),
    say(Iori,
        {"甲斐から『ここで戸を開けて待つ』。帰りに列車がくぐる鉄道水門は、まだ上がってる。",
         "Kai says he'll keep the doors open and wait. The rail gate's still up for the return trip."}),
    say(Tomoe,
        {"ホームの水だけなら、足元の小さな排水弁から抜ける。でも、その先にあるのは病棟の一階だ。",
         "I can drain the platform through that little valve at my feet. But it empties onto the ground floor of the hospital."}),
    say(Nagi,
        {"あの一階には、まだ患者さんがいるよ。ほかに水を逃がせる場所はある？",
         "There are still patients down there. Where else can we send the water?"}),
    say(Tomoe,
        {"……私の整備庫。ホームより一段低い。今は誰もいない。古い予備ポンプが一台あるだけ。",
         "My workshop. It's a step below the platform. Nobody in there now. Just one old backup pump."}),
    say(Nagi,
        {"あのポンプ、この前の停電で病棟の水をくみ出してくれたよね。少し待てば運べる？",
         "That's the pump that drained the ward in the blackout. If we wait a little, could we move it?"}),
    say(Tomoe,
        {"父が台を溶接して、私が配管したんだ。外すだけで半日だよ。……よく働いたね、あいつ。",
         "Dad welded the stand. I ran the pipes. Half a day just to unbolt it. That old thing sure earned its keep."}),
    say(Ritsu,
        {"巴、地下にいる榊所長は？　この車両を出したら、あの人を残すことになる。",
         "Tomoe, what about Chief Sakaki downstairs? If we send this car out, we're leaving the chief behind."}),
    say(Iori,
        {"所長は病棟のポンプを回してる。鉄道水門が閉まったら上の退避室へ。朝まで待てる部屋だ。",
         "The chief's keeping the ward pumps running. Once the gate shuts, there's a shelter upstairs. It's safe till morning."}),
    say(Tomoe,
        {"よし。整備庫に水を入れるよ。『逆潮』の装甲弁を割って。足元が見えたら、私が最後の人を乗せる。",
         "All right. Flood the workshop. Break the armored valve on Undertow. Once they can see the edge, I'll help the last one aboard."}),
};
inline constexpr DialogueLine tideworksVoices[] {
    tideworks[0], tideworks[1], tideworks[2], tideworks[3], tideworks[4], tideworks[5],
    tideworks[6], tideworks[7], tideworks[8], tideworks[9],
    say(Iori,
        {"所長は水門が閉じたら上の退避室へ。澪の沿線電話なら朝も車両を呼べる。迎えの場所はまだ分からない。",
         "The chief will head upstairs when the gate closes. We can call Seven back on Mio's phone in the morning. We still need a pickup point."}),
    say(Tomoe,
        {"澪、電話で甲斐さんに『足元が見えるまで待って』って。整備庫に水を流す。私の装甲弁を割って！",
         "Mio, tell Kai to wait till they can see their feet. I'll flood the workshop. Break my armored valve!"}),
};
inline constexpr DialogueLine tideworksGate[] {
    tideworks[0], tideworks[1], tideworks[2], tideworks[3], tideworks[4], tideworks[5],
    tideworks[6], tideworks[7], tideworks[8], tideworks[9],
    say(Iori,
        {"所長の返事は聞いた。水門が閉じたら上へ。夜が明けたら西の職員ホームで迎えを待つそうだ。",
         "The chief answered. Upstairs when the gate shuts. Then the west staff platform at first light."}),
    say(Tomoe,
        {"所長、西で待ってて。夜勤の子たちは先に乗せるよ。『逆潮』は整備庫に向けた。装甲弁を割って！",
         "Wait for us out west, Chief. I'll get the crew on board first. Undertow's lined up with the workshop. Break the valve!"}),
};
inline constexpr DialogueLine tideworksBoth[] {
    tideworks[0], tideworks[1], tideworks[2], tideworks[3], tideworks[4], tideworks[5],
    tideworks[6], tideworks[7], tideworks[8], tideworks[9],
    say(Iori,
        {"所長は水門が閉じたら上へ。朝の迎えは西の職員ホームだ。車両は澪の沿線電話で呼び戻せる。",
         "The chief will go upstairs when the gate shuts. West staff platform in the morning. Mio's phone can bring Seven back."}),
    say(Tomoe,
        {"迎えは朝、西だね。今はこのホームの子を帰そう。整備庫を開けるよ。私の装甲弁を割って！",
         "West at dawn, then. Let's get these kids home first. I'm opening the workshop. Break my valve!"}),
};
inline constexpr DialogueLine cathedral[] {
    say(Haruna,
        {"『センチネル』の榛名です。鉄道水門に七両目の前照灯が当たってる。……私にも見えています。",
         "Haruna on Sentinel. Seven's headlights are shining on the rail gate. Yes. I can see them too."}),
    say(Nagi,
        {"水はまだ赤線に届いてない。あの一両がくぐるまで、屋上に降りないで。",
         "The water hasn't reached the red line. Stay off the roof till that one car gets through."},
        {"夜勤の人たち、手すりを握ったまま待ってるよ。一両が通るまで、そこへ降りないで。",
         "The night crew's still hanging on to the handrails. Give them time to get through before you land."},
        {"七両目は水門の手前で停車。榛名さん、接点に着く前に甲斐さんを走らせたい。",
         "Seven's stopped just short of the gate. Haruna, let Kai get moving before you touch the contact."}),
    say(Haruna,
        {"水位標は読める？　下の白い線。あれが水に隠れたら扉を下ろす。巴が止めたのはその途中よ。",
         "Can you read the gauge? The lower line, in white. Once that goes under, the gate starts down. Tomoe stopped it halfway."}),
    say(Nagi,
        {"上の赤い線はまだ見える。あそこまでに下ろし始めれば間に合うんでしょう？",
         "I can still see the red line up top. As long as you start closing by then, we're in time, right?"}),
    say(Haruna,
        {"すんなり下りればね。前に扉が片側だけ噛んだ夜は、白で下ろして、閉じきった時には赤だった。",
         "If it runs clean. One night it jammed on one side. We started at white. By the time it shut, the water was at red."}),
    say(Haruna,
        {"その晩は、病棟のベッドを一つずつ二階へ上げたの。もし今日も扉が噛んだら？",
         "We carried the beds upstairs that night, one by one. What if the gate sticks again?"}),
    say(Nagi,
        {"間に合うとは言えない。赤に触れたら私が「閉めて」って言う。最後尾がまだ向こうでも。",
         "I can't promise we'll make it. If the water touches red, I'll say “Close it.” Even if the tail's still on the far side."}),
    say(Haruna,
        {"……甲斐さんにも、今の声は聞こえてるわよ。",
         "You know Kai can hear you saying that."}),
    say(Nagi,
        {"うん。この回線を開けておく。私が窓も水位も見てるから、甲斐さんは前を見て。",
         "I know. I'm keeping this channel open. Kai, eyes ahead. I'll watch the windows and the water."}),
    say(Nagi,
        {"甲斐さん、私が榛名機の前に出たら発車して。七両目が通るまで、ここの接点を守る。",
         "Kai, go as soon as I get in front of Sentinel. I'll guard the contact until Seven is through."},
        {"凪、最後尾を頼む。私が榛名機の前に出たら、甲斐さんに発車の合図を。",
         "Nagi, watch the tail. Signal Kai the second I cut in front of Sentinel."},
        {"凪の声は列車まで届いてる。私が榛名機の前に出たら発車だよ、甲斐さん。",
         "Nagi, they can hear you on the train. Kai, when I get in front of Sentinel, go."}),
    say(Haruna,
        {"窓の中の顔が見えるところで、それを言える？　……私は白線で閉める。降下します。",
         "Can you say that when you're close enough to see their faces? I close at white. Beginning descent."}),
};
inline constexpr DialogueLine cathedralVoices[] {
    cathedral[0],
    say(Nagi,
        {"澪が、明け方にもこの一両を呼べるようにしてくれた。まずは乗ってる人たちを帰したい。",
         "Mio found a way to call Seven back at dawn. First I want to get the people aboard her home."},
        {"あの一両には、もう一度迎えの仕事がある。夜勤の人たちが通るまで、接点を空けてほしい。",
         "That car has one more pickup to make. Stay clear of the contact till the crew's through."},
        {"七両目の呼出符号、朝の迎えのために控えてある。まず堤防駅に帰そう。いまだけ待って。",
         "I wrote down Seven's call code for the morning run. Let's get her back to Levee Station first. Just give us a minute."}),
    cathedral[2], cathedral[3], cathedral[4], cathedral[5], cathedral[6], cathedral[7], cathedral[8], cathedral[9],
    say(Haruna,
        {"その電話から「まだ閉めないで」って聞こえても？　……私は白線で閉める。",
         "Even if you hear someone on that phone begging you to wait? I close at white."}),
};
inline constexpr DialogueLine cathedralGate[] {
    cathedral[0],
    say(Nagi,
        {"車内に夜勤班がいる。榊さんが一人残って排水してる。あと一両ぶんだけ待って。",
         "The night crew's aboard. Sakaki stayed behind to keep the pumps running. Give us time for one car."},
        {"所長さんは私たちに迎えを頼んだよ。朝まで待たせる分、今の一両は帰したい。",
         "The chief asked us for a ride. We're already making them wait till morning. Let's get this car home."},
        {"地下から榊さんの声を聞いた。ポンプはまだ動く。七両目が通る間だけ待って。",
         "I heard Sakaki down below. The pumps are still running. Hold off just long enough for Seven to pass."}),
    cathedral[2], cathedral[3], cathedral[4], cathedral[5], cathedral[6], cathedral[7], cathedral[8], cathedral[9],
    say(Haruna,
        {"地下の榊さんも、その赤線に命を預けてるのよ。私には使い切れない。……そこを通して。",
         "Sakaki's life depends on that margin too. I can't spend the last of it. Let me through."}),
};
inline constexpr DialogueLine cathedralBoth[] {
    cathedral[0],
    say(Nagi,
        {"車内から澪の声。地下からは榊さんの声。両方聞いたよ。まずこの一両を帰したい。",
         "I heard Mio on the train. I heard Sakaki underground. First things first. Let's get Seven home."},
        {"西の職員ホームに朝の迎えを出すよ。そのためにも、この七両目を堤防駅へ帰したい。",
         "We've got a dawn pickup on the west staff platform. For that, I need Seven back at Levee Station."},
        {"夜明けに榊さんが待つ場所も、列車を呼ぶ電話もある。今はその七両目を通して。",
         "We know where Sakaki will be at dawn. We've got a phone to call the train. Now let that train through."}),
    cathedral[2], cathedral[3], cathedral[4], cathedral[5], cathedral[6], cathedral[7], cathedral[8], cathedral[9],
    say(Haruna,
        {"私だって朝の迎えを見たいわ。でも水が来てからじゃ、病棟のベッドは運べない。ここで閉める。",
         "I'd like to see that morning run too. But once the water comes, we can't move those beds. I'm closing the gate now."}),
};

// At dawn the signed closing time belongs to every route. The two independent
// calls determine who knows where to go and whether the carriage can be summoned.
inline constexpr DialogueLine epilogue[] {
    say(Ritsu,
        {"七両目が堤防駅に着いたよ。最後の人が降りるまで、甲斐さん、ずっと戸のそばに立ってた。",
         "Seven's back at Levee Station. Kai stood by the door till the last person got off."}),
    say(Nagi,
        {"榛名さんは？　機体から出たところまでしか見えなかった。",
         "And Haruna? I only saw her climb out."}),
    say(Ritsu,
        {"無事だよ。さっき硯が原簿を持ってきた。私の字の下、最後の一行を読んで。",
         "She's safe. Suzuri just brought me the ledger. Read the last line, right under my handwriting."}),
    say(Nagi,
        {"『最後尾の通過を確認。鉄道水門、閉鎖』。実際に閉めた時刻と、榛名さんの署名だ。",
         "“Tail clear. Rail gate closed.” The time it actually shut, and Haruna's signature."}),
    say(Iori,
        {"夜が明けた。水位は白線の下。鉄道水門が上がるよ。",
         "Daybreak. Water's below the white line. The rail gate's going up."}),
    say(Nagi,
        {"甲斐さん、沿線電話、まだ鳴る？　西の職員ホームに一人。迎えをお願い。",
         "Kai, does the track phone still ring? There's someone on the west staff platform. Go get them."}),
    say(Iori,
        {"うちの子が駅で聞いてる。あの窓際の切符、次の人も使えるかって。",
         "My little girl wants to know if the next passenger can use that ticket by the window."}),
    say(Ritsu,
        {"甲斐さん、もう行き先の札を裏返してる。杏、切符鋏を持って乗るんだよ。",
         "Kai's already flipped the destination board. Anzu, take your ticket punch and get on."}),
};
inline constexpr DialogueLine epilogueRollCall[] {
    epilogue[0], epilogue[1], epilogue[2], epilogue[3],
    say(Ritsu,
        {"杏、鉛筆をもう一本。夜勤の人、降りた順に名前を。……榊所長の行は空けておくね。",
         "Anzu, another pencil. I'll write down the names as they get off. I'll leave a line for Chief Sakaki."}),
    say(Iori,
        {"所長は水門が閉まるまでポンプ当番だった。上の退避室からは東と西、二つの職員口へ出られる。",
         "The chief stayed on pump duty till the gate shut. There are two staff exits from the shelter upstairs, east and west."}),
    say(Nagi,
        {"明るくなった。じゃあ東から回るよ。榊さんに会って、ここに名前を書いてもらおう。",
         "It's light now. I'll start on the east side. Let's find Sakaki and have them write their own name right here."},
        {"凪、東へ降りよう。西へ抜ける道は私が知ってる。",
         "Let's put down on the east side, Nagi. I know a way through to the west."},
        {"東へ降りるよ。凪、私が西の呼び出しも聞いてる。",
         "Setting down on the east side. Nagi, I'll keep an ear on the west line too."}),
};
inline constexpr DialogueLine epilogueVoices[] {
    epilogue[0], epilogue[1], epilogue[2], epilogue[3],
    say(Iori,
        {"澪が沿線電話の受話器を、降りたばかりの子に渡したよ。自分で所長を呼びたいんだって。",
         "Mio handed the track phone to a kid who'd just stepped off. They wanted to call the chief themselves."}),
    say(Ritsu,
        {"『所長、こっちに毛布ありますから』。あの子が残してた一枚、そういうことだったのか。",
         "“Chief, we've got a blanket for you.” So that's why that kid set one aside."}),
    say(Nagi,
        {"東と西、どっちから出るか分からない。甲斐さんは駅で待って。職員口は私たちが回るよ。",
         "Could be either exit. Kai, wait at the station. We'll check both staff entrances."}),
};
inline constexpr DialogueLine epilogueGate[] {
    epilogue[0], epilogue[1], epilogue[2], epilogue[3],
    say(Iori,
        {"西の職員ホーム、階段が水から出た。所長が待つって言ってた場所だ。着陸できるよ。",
         "The steps at the west staff platform are clear of the water. That's where the chief said to wait. We can land."}),
    say(Ritsu,
        {"降りたばかりの新人がタオルをくれたよ。『所長に渡して』って。凪、持っていって。",
         "The new hire handed me a towel on the way off the train. “For the chief.” Nagi, take it with you."}),
    say(Nagi,
        {"うん。今度は私が二度、叩く番。",
         "I will. My turn to knock twice."},
        {"西に降ろすよ。凪、ノックはあんたに任せた。",
         "Setting down on the west side. You do the knocking, Nagi."},
        {"階段のそばに降りる。凪、エンジンを切ったら扉を叩いて。",
         "I'll land by the steps. Nagi, knock on the door once I kill the engines."}),
};

// Sentinel radio cues run at bars 1, 4, 8 and immediately after the fatal hit.
inline constexpr DialogueLine bossLines[] {
    say(Haruna,
        {"七両目が発車した。接点を空けなさい。",
         "Seven's moving. Clear the contact."}),
    say(Iori,
        {"地下のポンプ、動いてる。水位、白線を四センチ越えた。",
         "Pumps running below. Four centimeters above white."}),
    say(Nagi,
        {"前照灯が扉の下に入った。まだ、最後尾が残ってる！",
         "Headlights under the gate. The tail's still out!"}),
    say(Haruna,
        {"閉鎖器が外れた。……榛名、脱出します。",
         "Closing gear's gone. Haruna ejecting."}),
};
inline constexpr DialogueLine bossWithoutGate[] {
    bossLines[0],
    say(Iori,
        {"水位標、こちらで読める。白線を四センチ越えた。",
         "I can see the gauge. Four centimeters above white."}),
    bossLines[2], bossLines[3],
};
inline constexpr DialogueLine extraPrologue[] {
    say(Nagi,
        {"七両目が堤防を渡った、その翌朝。窓を開けたら、外に干した手袋から湯気が立っていた。",
         "The morning after Seven crossed the levee, I opened the window. Steam was rising off the gloves I'd hung out to dry."},
        {"七両目が堤防を渡った、その翌朝。濡れた配達鞄を裏返すと、底から切符が一枚落ちた。",
         "The morning after Seven crossed the levee, I turned my wet courier bag inside out. A ticket fell out of the bottom."},
        {"七両目が堤防を渡った、その翌朝。久しぶりに、屋根を叩く雨音のない録音が取れた。",
         "The morning after Seven crossed the levee, I finally got a recording without the sound of rain on the roof."}),
    say(Nagi,
        {"六時。晴れた空で洪水のサイレンが鳴った。観測環の雨量計だけが、昨夜と同じ速さで回っている。",
         "Six o'clock. Flood sirens under a clear sky. Only the gauge on the observatory ring was spinning as fast as it had last night."},
        {"六時。朝便に荷を積み始めたところで洪水警報が鳴った。空は晴れているのに。",
         "Six o'clock. I was loading the morning deliveries when the flood alarm went off. Blue sky all the way out."},
        {"六時。洪水警報のあとに、かすかな声が入った。昨日と同じ雨量。同じ時刻。同じ咳払い。",
         "Six o'clock. A faint voice came through after the flood alarm. Same rainfall as yesterday. Same time. Same clearing of the throat."},true),
    say(Nagi,
        {"無線の向こうで女の人が言った。「空が見える人、雨が降っているか教えて」。私は手袋をはめた。自分で見てくる。",
         "A woman on the radio asked, “Can anyone see the sky? Tell me if it's raining.” I pulled on my gloves. I'd go see for myself."},
        {"観測環から女の人の声がした。「そっちから空が見える？」。見えるよ。返事が届くところまで飛んでいく。",
         "A woman's voice from the ring. “Can you see the sky from there?” Sure can. I'll fly up till you can hear me answer."},
        {"女の人が聞いた。「今朝の音、持ってきてくれる？」。録音機を膝にくくった。今度は空から届けよう。",
         "A woman asked, “Could you bring me the sound of this morning?” I strapped the recorder to my knee. Air delivery this time."}),
};
inline constexpr DialogueLine starGauge[] {
    say(Rikka,
        {"こちら測星儀、律花です。私の高度まで来たら、翼を水平にして。外輪の向こう、雲の底が見えますか。",
         "Rikka on Astrolabe. Level your wings when you reach my altitude. Can you see the underside of the clouds past the outer ring?"}),
    say(Nagi,
        {"見えるよ。雲の下は晴れてる。雨量計はどう？",
         "I can. It's clear below them. What does the gauge say?"},
        {"見えてる。配達鞄を干せるくらいだよ。そっちの雨量計は？",
         "Clear enough to dry my courier bag. How's your rain gauge?"},
        {"雲底は抜けています。そちらのマイクには、同じ咳が二度入った。録音ですか？",
         "Clear below the cloud base. Your mic picked up the same cough twice. Is that a recording?"}),
    say(Rikka,
        {"その通り。外のセンサーが壊れて、昨夜の観測が一周して戻ってきた。あと十分で街の防潮扉が閉まります。",
         "Exactly. The outside sensor failed. Last night's readings have looped back around. In ten minutes, the city's flood doors will close."}),
    say(Nagi,
        {"地上に手で止めてもらおう。",
         "Let's get someone on the ground to stop them by hand."},
        {"今ならまだ荷台も線路の上だよ。地上から止められる？",
         "There are still trucks halfway across the tracks. Can you stop the doors from the ground?"},
        {"地上の回線は生きてる。そっちで止められませんか？",
         "The ground channel's live. Can't they stop it from down there?"}),
    say(Rikka,
        {"その回線も観測波に埋まってます。私が測星儀を回す。光が切れた所から、翼の送信板を一枚ずつ落として。",
         "The telemetry's drowning them out. I'll turn Astrolabe. When the light goes dark, take the transmitter panels off my wings, one at a time."}),
    say(Nagi,
        {"あなたはどこに？",
         "Where will you be?"},
        {"操縦席まで切る気はないよ。どっちの翼から？",
         "I'd rather leave your cockpit in one piece. Which wing first?"},
        {"律花さん、操縦席の位置を声で送って。",
         "Rikka, talk me through it. Where's your cockpit?"}),
    say(Rikka,
        {"中央の青い灯の下。そこは外して。送信板を外せば、内輪にいる冴さんに声が届く。回すよ！",
         "Under the blue light in the center. Keep clear of it. Once the panels are off, Sae on the inner ring will hear us. Here goes!"}),
};
inline constexpr DialogueLine celestialClock[] {
    say(Sae,
        {"天球儀の冴。測星儀の風切り音が止まった。律花は？",
         "Sae on Orrery. I can't hear the wind over Astrolabe's wings anymore. Where's Rikka?"}),
    say(Nagi,
        {"無事だよ。送信板を外して、いま地上を呼んでる。警報を止めに来た。",
         "She's safe. The panels are off and she's calling the ground. I'm here to stop the alarm."},
        {"律花なら手を振ってたよ。冴さん、地上の線路から車が出切ってない。",
         "Rikka just waved at me. Sae, there are still trucks on the tracks down there."},
        {"律花さんの呼吸音をこちらで拾っています。冴さん、今なら地上へ送れます。",
         "I've got Rikka breathing on my channel. Sae, we can reach the ground now."}),
    say(Sae,
        {"地上にはもう一つ雨域がある。街が晴れたからって、山に降った分まで帳消しにはできない。だから私は扉を開けろとは言えない。",
         "There's another rain band upstream. The sky over the city is clear, but all that mountain rain is coming downriver. I can't order the doors open."}),
    say(Iori,
        {"上流の人に量水標を読んでもらいました。白線より下。五分前も、たった今もです。",
         "I asked the upstream station to read the gauge. Below the white line. Five minutes ago, and again just now."}),
    say(Sae,
        {"……その声を警報の代わりに流そう。内輪を手で止める。止めた途端、十枚の鏡が最後に見た雨を一斉に地上へ返す。",
         "We'll broadcast that voice instead. I'll stop the ring by hand. All ten mirrors will send the last rain they saw back down at once."}),
    say(Nagi,
        {"鏡は私が引き受ける。冴さんは上流の声を流して。",
         "I'll take the mirrors. Sae, put the upstream station on the air."},
        {"なら私が鏡を引き受ける。冴さん、荷を降ろす人たちにその声を届けて。",
         "Leave the mirrors to me. Sae, make sure the people unloading those trucks hear that voice."},
        {"上流の声、受け取りました。冴さんは送話を。反射はこっちで止めます。",
         "I have the upstream feed. Go ahead and transmit, Sae. I'll stop the reflections."}),
    say(Sae,
        {"止めるよ。……律花、書き出しの時刻を頼む。昨日の紙も捨てないで。ちゃんと昨日の欄に残して。",
         "Stopping now. Rikka, mark the start time. Keep yesterday's chart too. File it under yesterday."}),
};
inline constexpr DialogueLine observatoryMorning[] {
    say(Iori,
        {"開閉指令を取り消しました。堤防の扉、いま通過したトラックで最後です。",
         "Closure order canceled. That truck just through the levee gate was the last one."}),
    say(Rikka,
        {"雨量計を手でひと目盛り回したよ。冴さん、紙が動いた？",
         "I turned the gauge one notch by hand. Sae, did the paper move?"}),
    say(Sae,
        {"動いた。昨日の線の隣に、今朝の線が引けた。……上流の当番さん、次の読み上げもお願いできますか。",
         "It did. There's a line for this morning beside yesterday's. Upstream station, could you give us the next reading too?"}),
    say(Nagi,
        {"返事が聞こえた。「次は六時十五分」。私はその時間を、濡れた手袋の甲に書いた。",
         "I heard the answer. “Next one's at six fifteen.” I wrote the time on the back of my wet glove."},
        {"返事が聞こえた。「次は六時十五分」。帰ったら、律花に乾いた記録紙を一束届けよう。",
         "I heard the answer. “Next one's at six fifteen.” When I get back, I'll deliver a whole stack of dry chart paper to Rikka."},
        {"返事が聞こえた。「次は六時十五分」。私は録音を止めた。次は、次の声で残したい。",
         "I heard the answer. “Next one's at six fifteen.” I switched off the recorder. Next time, I want a fresh voice."}),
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
inline constexpr DialogueLine pilotDialogueLine(int scene, StoryState story, Pilot pilot, int index,
                                                  Language lang=Language::Japanese) {
    const auto original = dialogueFor(scene, story)[index].in(lang);
    if (pilot == Pilot::Kohaku && !original.kohaku.empty())
        return {scene==PrologueScene ? Speaker::Nagi : Speaker::Kohaku, original.kohaku, {}, {}, original.soundsFloodSiren};
    if (pilot == Pilot::Shion && !original.shion.empty())
        return {scene==PrologueScene ? Speaker::Nagi : Speaker::Shion, original.shion, {}, {}, original.soundsFloodSiren};
    return original;
}

namespace dialogue {

struct RadioReply {
    std::string_view name, text, englishName{}, englishText{};
    constexpr RadioReply in(Language lang) const {
        return lang==Language::English ? RadioReply{englishName,englishText} : *this;
    }
};

struct DistrictReport {
    DialogueLine afterMidboss;
    RadioReply afterBoss[3];
};

inline constexpr DistrictReport reports[] {
    {say(Anzu,{"最後の傘、渡ったよ。甲斐さん、踏切を開けます。","Last umbrella clear. Kai, opening the crossing."}),
     {{"甲斐","七両目、脇線に入った。","Kai","Seven's on the siding."},
      {"長谷川","よし、本線に戻した。……保線車、通過！","Hasegawa","Main line restored. Runaway clear!"},
      {"長谷川","甲斐さん、信号を見てくれ。高架まで青だ。","Hasegawa","Kai, you've got green all the way to the viaduct."}}},
    {say(Gen,{"腕が外れた。俺も橋脚に降りたぞ。","The arm's off. I'm down on the pier."}),
     {{"弦","一人、二人……三人。よし、全員降りた！","Gen","One, two... three. All down!"},
      {"燕","弦、ありがとう。甲斐さん、電気を戻すよ。","Tsubame","Thanks, Gen. Restoring power, Kai."},
      {"甲斐","車内灯がついた。これなら上れる。","Kai","Lights are on. We can make the climb."}}},
    {say(Toko,{"古い放送が止まった。朔、そっちに何が聞こえる？","Recording stopped. Saku, what do you hear now?"}),
     {{"朔","病棟、聞こえてます。……汀さん、そっちは？","Saku","I hear the ward. Migiwa, do you copy?"},
      {"汀","西も沈んだ！　真ん中の黄色いクレーンの下！","Migiwa","West flooded too! Under the yellow crane!"},
      {"甲斐","中央ホームだな。そっちに分岐を切り替える。","Kai","Center platform. Switching tracks now."}}},
    {say(Migiwa,{"網が外れた！　大丈夫、この人は私の艇に乗ったよ。","Net's off! We're both safe aboard."}),
     {{"甲斐","夜勤班が乗った。堤防駅へ戻るぞ。","Kai","Night crew aboard. Back to Levee Station."},
      {"伊織","水位、白線。鉄道水門が下り始めた。","Iori","Water at white. Rail gate descending."},
      {"巴","非常停止、押したよ。まだ一両くぐれる。","Tomoe","Emergency stop engaged. One car can squeeze through."}}},
    {say(Suzuri,{"手動盤が開いた。律さん、原簿は私が預かります。","Panel open. Ritsu, I'll guard the ledger."}),
     {{"甲斐","抜けた。最後尾も堤防側だ。","Kai","Clear. Tail past the levee."},
      {"凪","閉めて、巴さん。","Nagi","Close it, Tomoe."},
      {"巴","鉄道水門、閉鎖。……病棟の灯、見えるよ。","Tomoe","Gate shut. I can see the lights in the ward."}}},
    {say(Rikka,{"青い灯、見えてる？　私は無事。内輪の周波数を開くよ。","See the blue light? I'm safe. Opening the inner band."}),
     {{"律花","記録紙の継ぎ目、通過。","Rikka","Past the seam in the paper."},{"冴","針が戻った。地上の声をちょうだい。","Sae","Needle reset. Send me the ground feed."},{"伊織","観測環、受信しました。","Iori","Observatory, we hear you."}}},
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

inline constexpr float characterTime(Language language) {
    return language==Language::English ? .016f : DialogueCharacterSeconds;
}

inline constexpr float revealSeconds(std::string_view text,Language language=Language::Japanese) {
    return characterCount(text)*characterTime(language);
}

inline constexpr int revealedCharacters(std::string_view text,float age,Language language) {
    const int total=characterCount(text);
    if(age>=total*characterTime(language)) return total;
    return age>0.f ? static_cast<int>(age/characterTime(language)) : 0;
}

inline constexpr DialogueLine bossLineFor(int index, StoryState story, Pilot pilot = Pilot::Nagi,
                                          Language lang=Language::Japanese) {
    if (index == 2 && pilot == Pilot::Kohaku)
        return {Speaker::Kohaku, lang==Language::English ? "Nose is in. Nagi, watch the tail!" : "七両目の頭が入った。凪、お尻が抜けるまで見てて！"};
    if (index == 2 && pilot == Pilot::Shion)
        return {Speaker::Shion, lang==Language::English ? "Wheels under the gate. Nagi, watch the tail!" : "車輪の音が扉の下から返った。凪、最後尾を見て！"};
    return (story.gateLink ? dialogue::bossLines[index] : dialogue::bossWithoutGate[index]).in(lang);
}

struct StoryEnding {
    std::string_view title, first, second;
};

inline constexpr StoryEnding observatoryEnding{"六時十五分","観測環に新しい記録紙がかかる。次の観測時刻が来て、針がひと目盛り振れた。","冴が窓を開ける。今度は本当に、小さな雨が降っていた。"};

inline constexpr StoryEnding observatoryDawn{
    "Six Fifteen","Fresh paper on the ring. Right on time, the needle moves one notch.",
    "Sae opens the window. This time, a little rain really is falling."
};

inline constexpr StoryEnding endingFor(StoryState story,Language lang=Language::Japanese) {
    switch (story.ending()) {
    case Ending::FirstTrain:
        if(lang==Language::English)
            return {"First Train Back","Sakaki boards Seven out west. By the window lies the child's return ticket.",
                    "“Good for the return trip?” Anzu nods. Her punch clicks."};
        return {"折り返しの始発", "西の職員ホームで、榊が七両目に乗る。窓際に、あの子の往復券がある。", "「これ、帰りも使えるのか」　杏がうなずく。帰りの欄に、鋏が鳴った。"};
    case Ending::Voices:
        if(lang==Language::English)
            return {"Voices in Car Seven","At Levee Station, a young worker cradles the phone and waits.",
                    "On the window seat, the crew has folded the chief's work clothes."};
        return {"七両目の声", "堤防駅の七両目で、若い作業員が受話器を胸に抱いて待つ。", "窓際の一席に、仲間が畳んだ所長の作業着が置いてある。"};
    case Ending::Knocks:
        if(lang==Language::English)
            return {"Two Knocks","Nagi knocks twice. Two taps answer. An oily hand opens the west door.",
                    "Sakaki laughs. “Kid didn't climb on the seat in those boots, did they?”"};
        return {"二度のノック", "西の職員口。凪が二度叩くと、内側から二度。油のついた手が戸を開ける。", "「あいつ、長靴のまま座席に上がらなかったか」　榊が笑った。"};
    case Ending::RollCall:
        if(lang==Language::English)
            return {"Morning Roll Call","Anzu writes each name in order. Her pencil stops at Sakaki's line.",
                    "In the morning rain, Nagi pulls off a glove and knocks on the east door."};
        return {"朝の点呼", "降りた順に一人ずつ。榊の行で、杏の鉛筆が止まる。", "朝の雨の中、凪は東の職員口に立つ。手袋を外して、扉を叩いた。"};
    }
    return {};
}

} // namespace neon
