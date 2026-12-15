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
        {"救難艇『浮標』の汀。中央ホームの黄色いクレーン、梯子の下を見て。片方だけ、長靴が浮いてるでしょう。",
         "Migiwa on Buoy. Look under the yellow crane on the center platform. See that one rubber boot floating by the ladder?"}),
    say(Nagi,
        {"もう片方、見えた。梯子につかまってる人が履いてる。汀さん、そこまで艇を寄せられる？",
         "I see the other one. It’s on the foot of someone hanging on to the ladder. Can you get the boat in?"},
        {"もう片方、梯子の三段目だ。片手しか使えてない。私の翼で照らすよ。",
         "The other boot’s on the third rung. They’ve only got one hand free. I’ll light the way."},
        {"梯子のほうから呼笛が聞こえる。翼の灯りを振るね。汀さん、艇を入れられる？",
         "A whistle by the ladder. I’ll swing my light over. Can you get the boat in?"}),
    say(Migiwa,
        {"あと腕一本ぶん。封鎖網が艇の腹に巻きついてる。あの子の手まで、届かない。",
         "I’m an arm’s length short. The barrier net’s wrapped around my hull. I can’t reach that kid’s hand."}),
    say(Nagi,
        {"待って、白い管も絡んでる。いま網を引いたら、継ぎ目まで動いたよ。",
         "Wait. There’s a white pipe caught in it. The joint moved when you pulled the net."}),
    say(Migiwa,
        {"病棟の酸素管だ。……引くの、やめた。網の灯がついたよ。まもなく、この艇ごと電子雨に巻き込まれる。",
         "That’s the oxygen line to the ward. I’ve let go. The net just lit up. That puts my whole boat in the electronic rain."}),
    say(Nagi,
        {"艇で管をかばって。私が留め具を外す。長靴の子には、絶対、手を離さないでって。",
         "Shield the pipe with the boat. I’ll get those catches off. Tell the kid in the boots to hang on."},
        {"その子、梯子を握り直した。汀、艇を寄せて。私が網を外すよ。",
         "They've got a fresh grip on the ladder. Bring her in, Migiwa. I'll clear the net."},
        {"汀さん、管を艇の陰へ。留め金は見えてるよ。凪、梯子の人を見てて。",
         "Migiwa, shelter the pipe behind your hull. I see the fastener. Nagi, keep an eye on the ladder."}),
    say(Migiwa,
        {"管は艇の下に入れた。……ねえ、長靴、拾っといたから。もうちょっとだけ、そこにいて！　迎撃機、網をお願い！",
         "Pipe’s under cover. Hey, kid! I’ve got your boot. Hang on a little longer! Interceptor, take the net!"}),
};
inline constexpr DialogueLine buoyGate[] {
    buoyWatch[0],
    say(Nagi,
        {"榊さんとはさっき話せた。迎えは朝、西の職員ホーム。いま助けるのは、この子だね。",
         "I reached Sakaki. We’re meeting him at the west staff platform at dawn. Let’s get this one out now."},
        {"榊さんの迎えは夜明け、場所は西。いま艇に乗せるのは梯子の子だね。",
         "Sakaki's pickup is at dawn on the west side. Right now we've got somebody on a ladder to haul aboard."},
        {"地下の榊さんからは返事が来た。いまの呼笛は別の人。梯子の上だよ。",
         "Sakaki answered from underground. That whistle belongs to someone else, up on the ladder."}),
    buoyWatch[2], buoyWatch[3], buoyWatch[4], buoyWatch[5],
    say(Migiwa,
        {"所長に会ったら言っといて。「新人の長靴、両方そろってます」。管はかばったよ。網を外して！",
         "Tell the chief we found both the rookie’s boots. The pipe’s safe. Cut the net!"}),
};
inline constexpr DialogueLine waxArchive[] {
    say(Suzuri,
        {"『封蝋』の硯だ。迎撃機、ここは聖堂の記録庫だぞ。……七両目はどうした。",
         "Suzuri on Wax Seal. Interceptor, you’re over the Cathedral archive. What happened to Seven?"}),
    say(Nagi,
        {"七両目は水門の手前。夜勤班が乗ってる。ここへ来たのは私たちだけだよ。",
         "Seven's at the gate with the night crew aboard. We're the only ones who came ahead."},
        {"甲斐さんには水門の前で待ってもらった。こっちは榛名機を追って聖堂まで来たの。",
         "Kai's waiting at the gate. We followed Haruna's ship all the way to the Cathedral."},
        {"七両目は水門で停車中。甲斐さんの無線はそこから聞こえる。飛んできたのは私たちだけ。",
         "Seven's stopped at the gate. That's where Kai's signal is coming from. Only our ship came through."}),
    say(Iori,
        {"榛名機が屋上に降りると、止めた扉がまた動く。列車が抜けた瞬間に、地上の巴が自分で閉められるよう、手動盤を開けたい。",
         "When Haruna lands on the roof the gate will move again. We need the panel so Tomoe can close it herself the instant Seven clears."}),
    say(Suzuri,
        {"手動盤に封をしたのは、この原簿だ。律さん、ここを読んでくれ。自分の字が見えるだろ。",
         "This entry sealed the panel. Ritsu, read it back to me. You recognize the handwriting."}),
    say(Ritsu,
        {"「零番街、避難完了」。……私の署名です。夜勤班には別の迎えが出ると聞いて、住民の列車を先に出した。",
         "“District Zero evacuation complete.” My signature. They promised the night crew a van. I let the train take the residents first."}),
    say(Suzuri,
        {"その一行で街じゅうの封鎖機が動いた。……消しゴムは貸さんよ。消すと、何時から誰が待ってたか、家族に言えなくなる。",
         "That line woke every blockade drone in town. No eraser. Wipe out the time and I can’t tell a family how long someone’s been waiting."}),
    say(Ritsu,
        {"消しません。一行、足します。「救援車未着。夜勤班を七両目で堤防駅へ」。今の時刻で、もう一度、私の名前を。",
         "Leave it. I’m adding a line. “Van did not arrive. Night crew returning to Levee Station in Car Seven.” The time now. My name again."}),
    say(Suzuri,
        {"……届いた。これなら朝、どの駅で待てばいいか教えてやれる。封を切るぞ。外殻の封鎖機が起きる。",
         "Got it. Now I can tell them which station to go to in the morning. Breaking the seal. The drones in the shell will wake up."}),
    say(Suzuri,
        {"律さん、手動盤を頼む。原簿は私と一緒に降りる。上に残った殻を、頼んだよ。",
         "Ritsu, take the panel. I’m bringing the ledger down with me. The shell up there is yours."}),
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
        {"沿線電話の番号も書き添えた。原簿と私は降りるよ。電話が鳴ったら聞こえるよう、あの殻を黙らせてくれ。",
         "I’ve added the line number. I’m coming down with the ledger. Silence that shell so we can hear the phone ring."}),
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
        {"西の職員ホーム、当直一人。迎えの人に見せられる。私は原簿と降りるから、上の殻をはがしてくれ。",
         "West staff platform, one on duty. I can show that to the relief crew. I’m bringing the ledger down. Take out the shell."}),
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
        {"迎えの場所と電話の番号、同じ頁に書けたぞ。この一頁を持ち帰る。外殻は頼む！",
         "The pickup point and the phone number, on the same page at last. I’m bringing it home. The shell’s yours!"}),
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
        {"『逆潮』の巴だよ。汀の艇から新人が降りた。長靴の片方だけ、水がちゃぷちゃぷ言ってる。……よかった。そろったよ。",
         "Tomoe on Undertow. The new kid just stepped off Migiwa’s boat. One boot’s full of water. Listen to it slosh. That’s all of them."}),
    say(Nagi,
        {"七両目が中央ホームに着いた。甲斐さんが戸を開けたのに、先頭の人が立ち止まったよ。どうしたの？",
         "Seven just pulled up to the center platform. Kai opened the doors, but the first person in line stopped. What's wrong?"},
        {"甲斐さんが手を伸ばしてるのに、誰も車両に渡れない。巴、そっちから足元が見える？",
         "Kai's got a hand out, but nobody's stepping across. Tomoe, can you see their feet?"},
        {"扉が開く音がした。……足音が続かない。巴さん、ホームで何が起きてるの？",
         "I heard the doors open. No footsteps. What's happening on the platform, Tomoe?"}),
    say(Tomoe,
        {"ホームの縁が沈んだ。ほら、あの長靴が足場を探してる。あと一歩なのに、踏み出せないんだ。",
         "The edge of the platform’s underwater. See that boot feeling for a foothold? One step left and the kid can’t take it."}),
    say(Iori,
        {"甲斐から『ここで戸を開けて待つ』。帰りに列車がくぐる鉄道水門は、まだ上がってる。",
         "Kai says he'll keep the doors open and wait. The rail gate's still up for the return trip."}),
    say(Tomoe,
        {"私の足元に弁がある。こいつを開けば引く。……ただし、同じだけの水が病棟の一階へ行く。",
         "There’s a valve under my feet. Open it and the platform drains. Every drop goes straight into the first floor of the hospital."}),
    say(Nagi,
        {"あの一階には、まだ患者さんがいるよ。ほかに水を逃がせる場所はある？",
         "There are still patients down there. Where else can we send the water?"}),
    say(Tomoe,
        {"……私の整備庫。ホームより低いし、今は誰もいない。予備のポンプが一台あるだけさ。",
         "My workshop. Lower than the platform. Nobody in there now. Just a spare pump."}),
    say(Nagi,
        {"あのポンプ、前の停電のとき病棟を守ったやつだよね。運び出す時間、ある？",
         "That pump kept the ward dry in the blackout, didn’t it? Is there time to move it?"}),
    say(Tomoe,
        {"親父が台を溶接して、私が配管した。二人の名前、台に彫ってさ。……あれを外すのに半日はかかる。",
         "Dad welded the base. I ran the pipes. We carved our names in the steel. It’d take half a day to get it out."}),
    say(Ritsu,
        {"巴、整備庫に水を逃がすには『逆潮』の装甲弁を割るしかないよ。封鎖中は、弁が開くたびに弾も噴き出す。",
         "Tomoe, to drain into the shop we’ll have to break Undertow’s armor. While the district is sealed, each valve fires as it opens."}),
    say(Tomoe,
        {"レバーは私が押さえる。……ひとつだけ聞かせて。地下の榊所長、ここから水を流しても大丈夫なんだね？",
         "I’ll hold the lever. Tell me one thing first. Chief Sakaki’s down below. Will he be safe when I let the water in?"}),
    say(Iori,
        {"所長は地下で病棟の排水を続ける。水門が閉じたら上の退避室へ。朝まで待てる。",
         "The chief’s staying below to keep the ward dry. Once the gate shuts, he can wait till morning in the refuge upstairs."}),
    say(Tomoe,
        {"……よく働いたね、あいつ。整備庫に流すよ。私がレバーを引いてる間に、弁を割って！",
         "That old pump did good work. Send the water to the shop. Break the valve while I hold the lever!"}),
};
inline constexpr DialogueLine tideworksVoices[] {
    tideworks[0], tideworks[1], tideworks[2], tideworks[3], tideworks[4], tideworks[5],
    tideworks[6], tideworks[7], tideworks[8], tideworks[9], tideworks[10],
    say(Iori,
        {"榊所長は病棟の排水を終えたら退避室へ。澪の電話で朝の車両は呼べる。迎えの場所が分かれば……。",
         "Sakaki will go upstairs when the ward is dry. Mio’s phone can call a car back at dawn. If only we knew where."}),
    say(Tomoe,
        {"澪、甲斐さんに伝えて。あの子がひとりで渡れるまで、戸を開けといてって。整備庫へ流すよ。弁を割って！",
         "Mio, tell Kai to keep that door open till the kid can walk across. Flood my shop. Break the valve!"}),
};
inline constexpr DialogueLine tideworksGate[] {
    tideworks[0], tideworks[1], tideworks[2], tideworks[3], tideworks[4], tideworks[5],
    tideworks[6], tideworks[7], tideworks[8], tideworks[9], tideworks[10],
    say(Iori,
        {"所長は排水を終えたら上の退避室へ。朝、西の職員ホームで迎えを待つって。",
         "Once he’s done pumping, the chief will head upstairs. He’ll wait at the west staff platform at dawn."}),
    say(Tomoe,
        {"所長、朝、西で会おう。今はあの子に足場を返すよ。……整備庫に向けた。弁を割って！",
         "See you out west at dawn, Chief. Right now that kid needs a place to put a foot. I’ve aimed it at the shop. Break the valve!"}),
};
inline constexpr DialogueLine tideworksBoth[] {
    tideworks[0], tideworks[1], tideworks[2], tideworks[3], tideworks[4], tideworks[5],
    tideworks[6], tideworks[7], tideworks[8], tideworks[9], tideworks[10],
    say(Iori,
        {"所長は排水を終えたら退避室へ。朝、西の職員ホームへ出る。澪の電話で迎えを出せるぞ。",
         "The chief will wait upstairs. West staff platform at dawn. We can send Seven back for him on Mio’s line."}),
    say(Tomoe,
        {"なら、朝の迎えは私が行く。所長に、このポンプの最後の仕事を話してやりたい。……整備庫を開けるよ、今だ！",
         "I’ll go pick him up. I want to tell him about this pump’s last job. Opening the shop. Now!"}),
};
inline constexpr DialogueLine cathedral[] {
    say(Haruna,
        {"『センチネル』の榛名です。水門の下に、白い灯が二つ。……七両目からは、私の機体も見えてるでしょうね。",
         "Haruna on Sentinel. Two white lights under the gate. I suppose they can see me from Car Seven too."}),
    say(Nagi,
        {"水はまだ赤線に届いてない。あの一両がくぐるまで、屋上に降りないで。",
         "The water hasn't reached the red line. Stay off the roof till that one car gets through."},
        {"夜勤の人たち、手すりを握ったまま待ってるよ。一両が通るまで、そこへ降りないで。",
         "The night crew's still hanging on to the handrails. Give them time to get through before you land."},
        {"七両目は水門の手前で停車。榛名さん、接点に着く前に甲斐さんを走らせたい。",
         "Seven's stopped just short of the gate. Haruna, let Kai get moving before you touch the contact."}),
    say(Haruna,
        {"白い線はもう水の下よ。巴が非常停止を押した。私が屋上の接点に降りれば、また扉が動く。",
         "The white line is already underwater. Tomoe hit the emergency stop. When I touch the contact on this roof, the gate will move again."}),
    say(Nagi,
        {"待って。上の赤い線はまだ見える。あそこまでに下ろし始めれば、間に合うんでしょう？",
         "Wait. I can still see the red line. If we start closing before it goes under, we have time. Right?"}),
    say(Haruna,
        {"あの二本の間をね、私も昔、余った時間だと思ってた。白で下ろした夜に、一度だけ扉が片側で噛んだの。",
         "I used to think the space between those lines was time to spare. One night we started at white and one side of the gate jammed."}),
    say(Haruna,
        {"閉じきった時には赤だった。病棟で私が押してたベッドの車輪は、もう水の中。……今夜も噛んだら？",
         "It was at red when we got it shut. At the hospital, the wheels of the bed I was pushing were underwater. What if it jams tonight?"}),
    say(Nagi,
        {"……間に合うって、約束はできない。赤に触れたら私が「閉めて」って言う。最後尾が、まだ向こうでも。",
         "I can’t promise it’ll close in time. When the water touches red, I’ll say “Close it.” Even if the tail of the train is still out there."}),
    say(Haruna,
        {"甲斐さんにも、車内の人にも、今の声は聞こえたわよ。",
         "Kai heard that. So did everybody on that train."}),
    say(Nagi,
        {"うん。だから回線は切らない。甲斐さん、前を見て。水位と最後尾はこっちで見る。",
         "I know. That’s why I’m leaving this channel open. Kai, eyes ahead. I’ve got the waterline and the last window."}),
    say(Nagi,
        {"甲斐さん、私が榛名機の前に出たら発車して。七両目が通るまで、ここの接点を守る。",
         "Kai, go as soon as I get in front of Sentinel. I'll guard the contact until Seven is through."},
        {"凪、最後尾を頼む。私が榛名機の前に出たら、甲斐さんに発車の合図を。",
         "Nagi, watch the tail. Signal Kai the second I cut in front of Sentinel."},
        {"凪の声は列車まで届いてる。私が榛名機の前に出たら発車だよ、甲斐さん。",
         "Nagi, they can hear you on the train. Kai, when I get in front of Sentinel, go."}),
    say(Haruna,
        {"……私も回線を開けておく。どちらが扉を閉めたか、私の名前で書き残すわ。センチネル、降下。",
         "I’ll keep mine open too. Whoever closes that gate, I’ll sign my name to what happened. Sentinel descending."}),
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
        {"その電話から「まだ閉めないで」って聞こえても？　……私も回線を開けておく。降下するわ。",
         "Even if you hear them begging you to wait on that phone? I’ll leave my channel open too. Descending."}),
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
        {"榊さんが水をくみ出してくれてる間に、私は扉を下ろす。あの人の分の時間は使えない。……降下します。",
         "While Sakaki buys us time down there, I have to close the gate. I won’t spend his share of it. Descending."}),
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
        {"私だって朝の迎えを見たいわ。だから、私も最後まで聞いてる。病棟と、七両目の両方を。……降下します。",
         "I want to see that morning train too. I’ll stay on both lines till the end. The hospital and Seven. Descending."}),
};

// At dawn the signed closing time belongs to every route. The two independent
// calls determine who knows where to go and whether the carriage can be summoned.
inline constexpr DialogueLine epilogue[] {
    say(Ritsu,
        {"堤防駅、七両目から最後の一人が降りたよ。片っぽの長靴を逆さにしたら、水が出るわ出るわ。甲斐さん、やっと笑った。",
         "The last passenger stepped off Seven. You should’ve seen the water when the kid tipped that boot upside down. Kai finally laughed."}),
    say(Nagi,
        {"榛名さんは？　機体から出たところまでしか見えなかった。",
         "And Haruna? I only saw her climb out."}),
    say(Ritsu,
        {"無事。硯と二人で原簿を持ってきた。「通常閉鎖」に線を引いてある。……私の署名の下、読んで。",
         "Safe. She brought the ledger with Suzuri. She crossed out “routine closure.” Read the line below my signature."}),
    say(Nagi,
        {"「七両目、最後尾の通過を確認。鉄道水門、閉鎖」。……秒まで書いてある。榛名さんの字だ。",
         "“Car Seven clear. Tail confirmed. Rail gate closed.” She wrote the time to the second. Haruna’s hand."}),
    say(Iori,
        {"夜が明けた。水位は白線の下。鉄道水門が上がるよ。",
         "Daybreak. Water's below the white line. The rail gate's going up."}),
    say(Nagi,
        {"甲斐さん、沿線電話、まだ鳴る？　西の職員ホームに一人。迎えをお願い。",
         "Kai, does the track phone still ring? There's someone on the west staff platform. Go get them."}),
    say(Iori,
        {"うちの子が、ホームの端で手を上げてる。……今度は何を指さしてるんだろうね。",
         "My girl’s got her hand up at the end of the platform. What’s she pointing at this time?"}),
    say(Ritsu,
        {"今度は手を振ってるんだよ。……杏、切符鋏を持って乗りなさい。窓際の一席、ちゃんと空けてある。",
         "This time she’s waving. Anzu, take your ticket punch and get aboard. We’ve saved the window seat."}),
};
inline constexpr DialogueLine epilogueRollCall[] {
    epilogue[0], epilogue[1], epilogue[2], epilogue[3],
    say(Ritsu,
        {"杏、鉛筆をもう一本。降りた人の名前、一緒に書こう。……榊所長の行は、空けておくね。",
         "Anzu, get another pencil. Help me write down the names as they get off. We’ll leave a line for Chief Sakaki."}),
    say(Iori,
        {"所長は水門が閉まるまでポンプ当番だった。上の退避室からは東と西、二つの職員口へ出られる。",
         "The chief stayed on pump duty till the gate shut. There are two staff exits from the shelter upstairs, east and west."}),
    say(Nagi,
        {"東から回ってみる。……杏、鉛筆、一本貸して。榊さんのところは本人に書いてもらうから。",
         "I’ll start in the east. Anzu, can I borrow that pencil? I’d like Sakaki to write his own name."},
        {"凪、東へ降りよう。西へ抜ける道は私が知ってる。",
         "Let's put down on the east side, Nagi. I know a way through to the west."},
        {"東へ降りるよ。凪、私が西の呼び出しも聞いてる。",
         "Setting down on the east side. Nagi, I'll keep an ear on the west line too."}),
};
inline constexpr DialogueLine epilogueVoices[] {
    epilogue[0], epilogue[1], epilogue[2], epilogue[3],
    say(Iori,
        {"澪が七両目の受話器を、長靴の子に渡したよ。東も西も、沿線電話は同じ回線なんだって。",
         "Mio handed Seven’s receiver to the kid in the boots. The east and west exits share the same line."}),
    say(Ritsu,
        {"「所長、こっちに毛布ありますから」。……返事、聞こえた？",
         "“Chief, I’ve got a blanket here for you.” Did you hear an answer?"}),
    say(Nagi,
        {"二度、何かを叩く音。……東と西、どっちの電話だろう。甲斐さん、そこで待ってて。私が見てくる。",
         "Two knocks. Which phone was that? East or west? Stay there, Kai. I’ll go look."}),
};
inline constexpr DialogueLine epilogueGate[] {
    epilogue[0], epilogue[1], epilogue[2], epilogue[3],
    say(Iori,
        {"西の職員ホーム、階段が水から出た。所長が待つって言ってた場所だ。着陸できるよ。",
         "The steps at the west staff platform are clear of the water. That's where the chief said to wait. We can land."}),
    say(Ritsu,
        {"長靴の子から伝言。「呼んでも聞こえないから、二度、叩いて」。ポンプの音の中で、いつもそうしてたんだって。",
         "A message from the kid in the boots. “He won’t hear you call. Knock twice.” That’s how they talked over the pumps."}),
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
        {"七両目が堤防を渡った、その翌朝。病棟へ戻るトラックに、乾いた毛布を積んだ。雲ひとつない朝だった。",
         "The morning after Seven crossed the levee, I loaded dry blankets onto a hospital truck. Not a cloud in the sky."},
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
        {"こちら測星儀、律花です。翼を水平にして、外輪の向こうを見て。……そっちも、晴れてますか？",
         "Rikka on Astrolabe. Level your wings and look past the outer ring. Is it clear on your side, too?"}),
    say(Nagi,
        {"見えるよ。雲の下は晴れてる。雨量計はどう？",
         "I can. It's clear below them. What does the gauge say?"},
        {"見えてる。配達鞄を干せるくらいだよ。そっちの雨量計は？",
         "Clear enough to dry my courier bag. How's your rain gauge?"},
        {"雲底は抜けています。そちらのマイクには、同じ咳が二度入った。録音ですか？",
         "Clear below the cloud base. Your mic picked up the same cough twice. Is that a recording?"}),
    say(Rikka,
        {"こっちでは同じ雨粒が三度、同じ秒に落ちた。昨夜の記録が環を回ってる。次に一周したら、防潮扉が閉まるんです。",
         "The same drop of rain fell three times, right down to the second. Last night’s record is circling the ring. One more lap and the flood doors close."}),
    say(Nagi,
        {"いま堤防を渡ってるのは病棟に戻るトラックだよ。地上の人には知らせた？",
         "Those trucks crossing the levee are heading back to the hospital. Did you reach the ground crew?"},
        {"堤防の途中に毛布を積んだ車がいる。私が荷を積んだ車だよ。地上に連絡は？",
         "That truck halfway across the levee is carrying blankets. I loaded it myself. Have you reached the ground?"},
        {"地上から車列の音が聞こえる。あの人たちには、こっちの声が届かない？",
         "I can hear a convoy down there. Can they hear us?"}),
    say(Rikka,
        {"昨夜の雨音で埋まって、どこにも届かない。測星儀の送信板は五枚。私が外輪を回すから、一枚ずつ止めて。",
         "Last night’s rain is drowning us out. Astrolabe has five transmitters. I’ll turn the outer ring. Shut them down one by one."}),
    say(Nagi,
        {"五枚とも外したら、あなたの機体はどうなるの？",
         "And what happens to your ship when all five are gone?"},
        {"律花、全部外したあと、あんたは何で飛ぶのさ。",
         "Rikka, what are you going to fly home in when those come off?"},
        {"律花さん、五枚目を外したあとも、あなたの声は聞こえる？",
         "Rikka, will I still hear you when the fifth one goes?"}),
    say(Rikka,
        {"青い灯のついた操縦席だけ、先に切り離す。五枚目の音が消えたら、冴さんを呼んで。……回します！",
         "I’ll separate the blue-lit cockpit first. When the fifth one falls silent, call Sae. Here we go!"}),
};
inline constexpr DialogueLine celestialClock[] {
    say(Sae,
        {"天球儀の冴。五つ目の音が消えた。……青い灯は？　律花はそこにいる？",
         "Sae on Orrery. The fifth note’s gone. Where’s the blue light? Is Rikka with you?"}),
    say(Nagi,
        {"無事だよ。送信板を外して、いま地上を呼んでる。警報を止めに来た。",
         "She's safe. The panels are off and she's calling the ground. I'm here to stop the alarm."},
        {"律花なら手を振ってたよ。冴さん、地上の線路から車が出切ってない。",
         "Rikka just waved at me. Sae, there are still trucks on the tracks down there."},
        {"律花さんの呼吸音をこちらで拾っています。冴さん、今なら地上へ送れます。",
         "I've got Rikka breathing on my channel. Sae, we can reach the ground now."}),
    say(Sae,
        {"山の向こうが、ここからは見えないの。前に一度、晴れた街に川の水が来た。橋の上で、雨靴を履いてたのは私だけだった。",
         "I can’t see past the mountains. Once the river came up under a clear sky. On that whole bridge, I was the only one wearing boots."}),
    say(Iori,
        {"上流の当番さんに、川の目盛りを読んでもらいました。五分前も、たった今も、白線の下。……ご本人に代わります。",
         "The upstream watch read the river gauge for us. Below white five minutes ago, still below now. I’ll put them on."}),
    say(Sae,
        {"……聞こえた。あの人の声を街に流したい。内輪を止めると、十枚の鏡が順に、昨夜の雨を地上へ返す。そこを通せる？",
         "I hear them. I want the city to hear them too. When I stop the inner ring, ten mirrors will send last night’s rain back, one after another. Can you get that voice through?"}),
    say(Nagi,
        {"十枚、私が引き受ける。冴さん、今の声を流して。地上の最後の一台が、橋を渡りきるまで。",
         "I’ll take all ten. Put that voice on the air, Sae. Keep it there till the last truck crosses."},
        {"なら私が鏡を引き受ける。冴さん、荷を降ろす人たちにその声を届けて。",
         "Leave the mirrors to me. Sae, make sure the people unloading those trucks hear that voice."},
        {"上流の声、受け取りました。冴さんは送話を。反射はこっちで止めます。",
         "I have the upstream feed. Go ahead and transmit, Sae. I'll stop the reflections."}),
    say(Sae,
        {"律花、記録紙を一枚。昨日のは捨てないでね。……針を上げます。今日の最初の一行は、あなたたちが見た空の話から。",
         "Rikka, a fresh chart. Keep yesterday’s safe. Lifting the pen. Start today’s record with the sky you all saw."}),
};
inline constexpr DialogueLine observatoryMorning[] {
    say(Iori,
        {"最後の一台、堤防を渡りました。運転席から、こっちに手を振ってる。",
         "Last truck across the levee. The driver’s waving at us."}),
    say(Rikka,
        {"冴さん。今度は窓を開けて、雨量計を手でひと目盛り。そっちの紙、動いた？",
         "Sae, I’ve opened the window and turned the gauge one notch by hand. Did the paper move?"}),
    say(Sae,
        {"うん。今朝の欄に、ちいさな点が一つ。……上流の当番さん、次の水位も、あなたの声で聞かせてくれる？",
         "Yes. One little dot in this morning’s column. Upstream station, will you read us the next level yourself?"}),
    say(Nagi,
        {"「次は六時十五分」。手袋の甲にそう書いた。……今度は、私から先に、あの車に手を振った。",
         "“Next reading at six fifteen.” I wrote it on my glove. This time I waved first."},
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
    {say(Anzu,{"渡ったよ！　見て、傘を振ってくれてる。","Made it! Look, they’re waving that umbrella."}),
     {{"甲斐","七両目、脇線に入った。","Kai","Seven's on the siding."},
      {"長谷川","今だ！　本線に戻した。保線車、通過！","Hasegawa","Now! Switch back. He’s through!"},
      {"長谷川","……聞こえるか。あいつ、笑ってるよ。","Hasegawa","Hear that? The kid’s laughing."}}},
    {say(Gen,{"腕が外れた。……よし、俺もはしごを降りるぞ。","Arm’s free. Right. My turn on the ladder."}),
     {{"弦","一人、二人……三人。よし、全員降りた！","Gen","One, two... three. All down!"},
      {"燕","弦、ありがとう。甲斐さん、電気を戻すよ。","Tsubame","Thanks, Gen. Restoring power, Kai."},
      {"甲斐","車内灯がついた。これなら上れる。","Kai","Lights are on. We can make the climb."}}},
    {say(Toko,{"古い放送が止まった。朔、そっちに何が聞こえる？","Recording stopped. Saku, what do you hear now?"}),
     {{"朔","病棟、聞こえてます。……汀さん、そっちは？","Saku","I hear the ward. Migiwa, do you copy?"},
      {"汀","西も沈んだ！　真ん中の黄色いクレーンの下！","Migiwa","West flooded too! Under the yellow crane!"},
      {"甲斐","中央ホームだな。そっちに分岐を切り替える。","Kai","Center platform. Switching tracks now."}}},
    {say(Migiwa,{"手が届いた！　長靴は、ここ。右と左。","Got you! Here are your boots. Left and right."}),
     {{"甲斐","夜勤班が乗った。堤防駅へ戻るぞ。","Kai","Night crew aboard. Back to Levee Station."},
      {"伊織","水位、白線。鉄道水門が下り始めた。","Iori","Water at white. Rail gate descending."},
      {"巴","非常停止、押したよ。まだ一両くぐれる。","Tomoe","Emergency stop engaged. One car can squeeze through."}}},
    {say(Suzuri,{"巴、手動盤が開いた。原簿は私の手にある。","Panel open, Tomoe. The ledger’s safe."}),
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

// Wait *before the next word*. The last stop never leaves a finished
// message waiting for an invisible character, even in the radio history.
inline constexpr float readingBeat(std::string_view previous,std::string_view current) {
    if(previous.empty() || current=="」" || current=="』" || current=="”") return 0.f;
    if(previous=="…") return current=="…" ? 0.f : .19f;
    if(previous==".") return current=="." ? 0.f : .12f;
    if(previous=="。" || previous=="？" || previous=="！" || previous=="!" || previous=="?")
        return current=="…" || current=="!" || current=="?" ? 0.f : .12f;
    if(previous=="、" || previous==",") return .057f;
    if(previous=="—") return .09f;
    return 0.f;
}

struct TextReveal { int count{}; float seconds{}; };

inline constexpr TextReveal readLine(std::string_view text,Language language,float age) {
    TextReveal reveal;
    std::string_view previous;
    while(!text.empty()) {
        const auto glyph=firstGlyph(text);
        const float time=reveal.seconds+(characterTime(language)+readingBeat(previous,glyph));
        if(time>age) break;
        ++reveal.count;
        reveal.seconds=time;
        text.remove_prefix(glyph.size());
        previous=glyph;
    }
    return reveal;
}

inline constexpr float revealSeconds(std::string_view text,Language language=Language::Japanese) {
    // Every glyph including its longest possible pause takes less than a second.
    return readLine(text,language,static_cast<float>(text.size())).seconds;
}

inline constexpr int revealedCharacters(std::string_view text,float age,Language language) {
    return readLine(text,language,age).count;
}

// Short calls in the silence between bars. The press, measurement and
// question on the radio precede their answers on the arrival board.
inline constexpr std::optional<DialogueLine> watchCall(int sector,bool escort,int bar,
                                                        StoryState route,Pilot pilot,Language language) {
    using enum Speaker;
    using dialogue::say;
    if(bar<2 || sector<1 || sector>ExtraSector) return {};
    const auto& which=escort?midbossFor(sector):bossFor(sector);
    const bool last=bar==which.phases;
    if(bar>which.phases || (!last && bar!=(which.phases+1)/2)) return {};
    const auto reply=[&](DialogueLine d) {
        const auto line=d.in(language);
        if(pilot==Pilot::Kohaku && !line.kohaku.empty()) return DialogueLine{Kohaku,line.kohaku};
        if(pilot==Pilot::Shion && !line.shion.empty()) return DialogueLine{Shion,line.shion};
        return line;
    };
    if(escort) {
        if(!last) return {};
        switch(sector) {
        case 1: return reply(say(Anzu,{"もう一歩。ほら、そこに灯りを置くよ。","One more step. Follow my light."}));
        case 2: return reply(say(Gen,{"よし、線が屋根から浮いたぞ！","The wire’s clear of the roof!"}));
        case 3: return reply(say(Toko,{"今の「こちら」……昨日にはなかった。","That “hello” wasn’t there yesterday."}));
        case 4: return reply(say(Migiwa,{"指が触れた！　あと、ほんの少し。","Our fingers touched! Just a little closer."}));
        case 5: return reply(say(Suzuri,{"律さん。二行とも、ここにあるよ。","Ritsu. Both entries are safe."}));
        case ExtraSector: return reply(say(Rikka,{"青い灯は外輪を離れた。残り一枚！","Blue light clear of the rim. One to go!"}));
        }
    }
    switch(sector) {
    case 1:
        if(!last) return reply(say(Hasegawa,{"ここからじゃ、最後尾が見えん！","I can’t see the tail from here!"}));
        return reply(say(Nagi,{"私には見える。合図、見逃さないで。","I can. Watch for my signal."},
                              {"車止めが見えた。ここなら任せて。","I see the buffer. Leave it to me."},
                              {"継ぎ目の音、そっちにも送るよ。","I’ll patch you in to the rails."}));
    case 2:
        if(!last) return reply(say(Tsubame,{"一人。……あと二人。","One down. Two to go."}));
        if(route.carriageVoice) return reply(say(Tsubame,{"二人。澪、電話はそのまま！","Two. Hold the line, Mio!"}));
        return reply(say(Tsubame,{"二人。最後の靴がまだ見えない。","Two. Still waiting for that last boot."}));
    case 3:
        if(!last) return reply(say(Saku,{"塔の向こう、誰かが笛を吹いてる。","There’s a whistle beyond the tower."}));
        if(route.carriageVoice) return reply(say(Saku,{"澪さん、もうすぐ声が届きます。","Mio, get ready to take the call!"}));
        return reply(say(Saku,{"汀さん！　もう一度、ゆっくり！","Migiwa! Say it again, slowly!"}));
    case 4:
        if(!last) return reply(say(Tomoe,{"親父の名前のとこまで、水が来た。","The water’s up to Dad’s name."}));
        if(route.gateLink) return reply(say(Tomoe,{"所長、あの子が一歩、踏み出したよ。","Chief! The kid just took a step."}));
        return reply(say(Tomoe,{"あの子が一歩、踏み出したよ！","The kid just took a step!"}));
    case ExtraSector:
        if(!last) return reply(say(Sae,{"四枚、晴れ。五枚目、まだ雨。","Four clear. Rain in the fifth."}));
        return reply(say(Sae,{"最後の鏡よ。橋を渡る音がする。","Last mirror. I can hear the bridge."}));
    default: return {}; // The Sentinel uses its own four-beat call.
    }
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
