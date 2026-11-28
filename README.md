# 零番街の電子雨 · District Zero Rain

『零番街の電子雨』は、C++製ゲームエンジン **TsukinoEngine** で開発した、Windows x64 向けの一人用縦スクロール弾幕シューティングです。朱赤い空が映る旧市街を発進し、高架環状線と天楼通信街を抜け、中枢聖堂の番人〈センチネル〉に挑みます。1周の目安は約2分です。[TsukinoEngine 公式リポジトリ](https://github.com/tsukinokun/TsukinoEngine)

**[Windows x64 版をダウンロード（ZIP）](https://github.com/HarukiExplorer/district-zero-rain/releases/latest/download/DistrictZeroRain-Windows-x64.zip)** · [30秒の実機PV（MP4）][trailer] · [リリース一覧](https://github.com/HarukiExplorer/district-zero-rain/releases)

[![雨に濡れたコックピットのパイロットと『零番街の電子雨』のタイトル。クリックで実機PVを開く](media/DistrictZeroRain-PV.jpg)][trailer]

## 遊び方

ZIPを展開し、フォルダー内の `DistrictZeroRain.exe` を起動してください。タイトル画面で「出撃する」を選ぶと、道中曲「ケルトの弾幕」とともに戦闘が始まります。

ショットを撃ちながら画面いっぱいに移動し、弾が迫ったら低速移動で機体中央の当たり判定を確認できます。敵弾をぎりぎりでかわすとグレイズで加点。敵の銃口の予告光から次の射線を読み、逃げ道が塞がったらボムで画面内の敵弾を消せます。

| 雨の旧市街 | 中枢聖堂のセンチネル |
| --- | --- |
| [![赤い空が映る水路の上で、敵編隊の扇弾をかわす自機](media/Gameplay.jpg)](media/Gameplay.jpg) | [![金と紅の弾が逆向きに広がる二重螺旋と、その懐に入る自機](media/Sentinel.jpg)](media/Sentinel.jpg) |

### 操作

| 操作 | キーボード | ゲームパッド |
| --- | --- | --- |
| 出撃・再挑戦 | Enter | Start / A |
| 移動 | 矢印キー / WASD | 左スティック / 十字キー |
| ショット | Z / Space を長押し | A を長押し |
| 低速移動・当たり判定表示 | Shift を長押し | LB を長押し |
| ボム | X | B |
| 一時停止・再開 | Esc / P | Start |
| タイトルへ戻る | ポーズ中に Q、リザルト画面で Esc | ポーズ・リザルト画面で Back |

F11で全画面表示を、Mでミュートを切り替えます。メニューはマウスでも選択できます。ゲームから別のウィンドウに切り替えると、戦闘は一時停止します。最高得点と音の設定はWindowsユーザーごとに保存されます。

## ソースからビルドする

Windows環境でGitとVisual Studioの「C++ によるデスクトップ開発」を使用します。x64用MSVC、Windows SDK、「Windows 用 C++ CMake ツール」をインストールしてください。動作確認環境はWindows 11 x64とVisual Studio Community 2026です。

PowerShellでリポジトリをエンジンごと取得し、Debug版をビルドして起動します。

```powershell
git -c core.longpaths=true clone --recurse-submodules --shallow-submodules https://github.com/HarukiExplorer/district-zero-rain.git
cd district-zero-rain
.\build.cmd
.\bin\Debug\DistrictZeroRain.exe
```

既存のクローンにエンジンと依存ライブラリを揃えるには、リポジトリのルートで次を実行します。

```powershell
git -c core.longpaths=true submodule update --init --recursive --depth 1
```

`.\build.cmd` はビルド後にゲーム進行テストを実行します。配布用には `.\build.cmd Release` を使います。テストが通ると、実行ファイル・画像・音声・コンパイル済みシェーダーが `dist/DistrictZeroRain-Windows-x64.zip` にまとまります。

弾幕パターンは `Game.cpp`、描画と音の演出はそれぞれ `Presentation.cpp`、`Sound.cpp` にまとまっています。[ゲームのソース](https://github.com/HarukiExplorer/district-zero-rain/tree/main/src) · [シェーダー](https://github.com/HarukiExplorer/district-zero-rain/tree/main/Assets/Shaders)

## エンジンと素材

- **ゲームエンジン**　tsukinokun氏のTsukinoEngineを使用しています。シーン管理、入力、振動、音声、スプライト描画を利用し、街の雨やボムの衝撃波は本作用のシェーダーで描いています。[使用したエンジンのソース](https://github.com/tsukinokun/TsukinoEngine/tree/070c39357ba7ff83f8c89c95f6b0c5f7fdafbdff) · [ゲーム開発ガイド](https://github.com/tsukinokun/TsukinoEngine/blob/070c39357ba7ff83f8c89c95f6b0c5f7fdafbdff/GAMEDEV.md)
- **音楽・効果音**　道中曲「ケルトの弾幕」はオリジナル音源を可逆圧縮のFLACで収録しています。タイトル、ボス、エンディングの音楽と効果音も本作用に制作しました。
- **アート**　パイロットのキービジュアル、街区の背景、機体のイラストはImageGenで制作しました。

[trailer]: https://github.com/HarukiExplorer/district-zero-rain/releases/download/v1.1.0/DistrictZeroRain-PV-TitleMix.mp4
