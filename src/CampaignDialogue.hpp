#pragma once

#include <array>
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
    {Ritsu, "凪、機体を降ろせ。旧市街の避難は終わった。次は検問機に撃たせる。"},
    {Nagi, "じゃあ、この音は何？　運転士がさっきから汽笛を鳴らしてる。"},
    {Ritsu, "……七両目だ。名簿にない人を甲斐が乗せた。検問はまだ生きてる。"},
    {Nagi, "七両ぶんの道を空ける。律、せめて踏切は下ろしておいて。"},
};
inline constexpr DialogueLine viaduct[] {
    {Iori, "その列車を止めろ。高架の送電線はもう潮門と一本しかない。"},
    {Nagi, "止めたら最後尾が水に浸かる。車内の声をそっちへ回そうか。"},
    {Iori, "聞こえてる。あの車両を降りて、俺だけ管制室に来たんだ。"},
    {Nagi, "なら聞いてて。甲斐が予備電池に切り替える。列車は自分の足で走る。"},
};
inline constexpr DialogueLine relayDistrict[] {
    {Ritsu, "澪が拾った記録を見た。列車が区外へ出れば、聖堂はここを無人と判定する。"},
    {Nagi, "そうしたら潮門の電源まで切れる。まだ変電所に人がいるのに。"},
    {Ritsu, "検問を開けた。私の命令だ。ここから先は聖堂の直属機だから、気をつけて。"},
    {Nagi, "ありがとう、律。澪に伝えて。変電所の回線を一本、空けておいて。"},
};
inline constexpr DialogueLine tideworks[] {
    {Iori, "榊さんに代われ。列車が抜ける。今ならあの人も変電所から出られる。"},
    {Nagi, "榊さんはもう持ち場にいる。潮門が閉じるまで手動のレバーを支えるって。"},
    {Iori, "……昔から返事の代わりに、あのレバーを二度叩く人だった。"},
    {Nagi, "回線は切らないで。私も帰りに、その音を聞く。"},
};
inline constexpr DialogueLine cathedral[] {
    {Sentinel, "避難列車の通過を確認。零番街の在留者、零。潮門への送電を終了する。"},
    {Nagi, "その回線を聞いて。二度、金属を叩く音がするでしょう。"},
    {Sentinel, "識別番号なし。復旧手順を続行する。迎撃機は退避せよ。"},
    {Nagi, "あの人の名前は榊。あの人が手を離せるまで、私はここを退かない。"},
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
inline constexpr std::array<std::span<const DialogueLine>, 6> scenes{
    oldQuarter, viaduct, relayDistrict, tideworks, cathedral, epilogue
};

// One line per Sentinel phase (entry, second, third), then one as it breaks apart.
inline constexpr DialogueLine bossLines[] {
    {Sentinel, "迎撃機を確認。避難完了区域への侵入を排除する。"},
    {Sentinel, "在留者、零。在留者、零。……送電回線に、未登録の打音を検出。"},
    {Nagi, "聞こえるでしょう。あれが、ここにいる人の返事だよ。"},
    {Sentinel, "……在留者、一。潮門への送電を、継続——"},
};
} // namespace dialogue

// Scene 1..5 opens each district. EpilogueScene closes the campaign.
inline constexpr int EpilogueScene = 6;

inline constexpr std::span<const DialogueLine> dialogueFor(int scene) {
    if (scene < 1 || scene > static_cast<int>(dialogue::scenes.size())) return {};
    return dialogue::scenes[scene - 1];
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

inline constexpr Speaker opponentFor(int sector) {
    const auto scene = dialogueFor(sector);
    return scene.empty() ? Speaker::Sentinel : scene.front().speaker;
}

} // namespace neon
