# 零番街の電子雨

**District Zero Rain** は、雨に沈む都市を飛ぶ、Windows x64 向けの一人用縦スクロール弾幕シューティングです。朱赤い空が水面に映る旧市街から、高架環状線、天楼通信街を抜け、中枢聖堂の番人〈センチネル〉に挑みます。1周の目安は約2分です。

[![30秒の公式PV。タイトル画面で「出撃する」を選ぶとコックピットが開き、「ケルトの弾幕」が流れる旧市街へ](media/DistrictZeroRain-PV.jpg)](https://github.com/HarukiExplorer/district-zero-rain/releases/download/v1.1.0/DistrictZeroRain-PV-TitleMix.mp4)

道中のテーマ曲は「ケルトの弾幕」。3つの区域を通して流れ、ボスの登場で戦闘曲に切り替わります。ウィンドウを広げると飛べる範囲も広がります。[旧市街の戦闘画面](media/Gameplay.jpg)

## 遊ぶ

[Windows 版の配布ページ](https://github.com/HarukiExplorer/district-zero-rain/releases/latest) から `DistrictZeroRain-Windows-x64.zip` をダウンロードし、フォルダーに展開して `DistrictZeroRain.exe` を起動してください。

| 操作 | キーボード | ゲームパッド |
|---|---|---|
| 出撃・再挑戦 | Enter | Start / A |
| 移動 | 矢印 / WASD | 左スティック / 十字キー |
| ショット | Z / Space を長押し | A を長押し |
| 低速移動・当たり判定の表示 | Shift を長押し | LB を長押し |
| ボム | X | B |
| 一時停止・再開 | Esc / P | Start |
| ミュート・全画面切り替え | M・F11 | — |

機体中央の小さな判定を弾に当てず、近くをかすめると得点が入ります。二重の扇弾はそれぞれ速さが異なり、敵の銃口の光で両方の射線を読めます。ボスの最終形態では、青緑の印の間を抜ければ、続けて降る二列の弾もかわせます。逃げ場がなくなったらボムで弾を消せます。

出撃・再挑戦・ポーズメニューはマウスでも選べます。ポーズ中の Q またはリザルト画面の Esc でタイトルへ戻ります。別のウィンドウへ切り替えると戦闘は一時停止します。最高得点と音の設定は Windows のユーザーごとに保存します。

## ソースからビルドする

Git と、Visual Studio の「C++ によるデスクトップ開発」を使用します。ワークロードには x64 MSVC、Windows SDK、「Windows 用 C++ CMake ツール」を含めてください。動作確認環境は Windows 11 x64、Visual Studio Community 2026 です。

初めて取得するときは、PowerShell で次を実行します。初回はエンジン、依存ライブラリ、シェーダーもビルドするため、時間がかかります。

```powershell
git -c core.longpaths=true clone --recurse-submodules --shallow-submodules https://github.com/HarukiExplorer/district-zero-rain.git
cd district-zero-rain
.\build.cmd
.\bin\Debug\DistrictZeroRain.exe
```

すでにクローンしてある場合は、リポジトリのルートで次を実行すると、指定バージョンの依存関係を揃えられます。

```powershell
git -c core.longpaths=true submodule update --init --recursive --depth 1
```

通常の `.\build.cmd` は Debug 版をビルドし、ゲーム進行テストを実行します。`.\build.cmd Release` は Release 版のテスト後に、ゲーム本体・画像・音源・コンパイル済みシェーダーをまとめた `dist/DistrictZeroRain-Windows-x64.zip` を生成します。

弾幕とステージ進行は [src/Game.cpp](src/Game.cpp)、入力と固定刻みの更新は [src/main.cpp](src/main.cpp)、描画は [src/Presentation.cpp](src/Presentation.cpp) と [Assets/Shaders](Assets/Shaders)、音響は [src/Sound.cpp](src/Sound.cpp) にあります。画像は ImageGen で制作しました。「ケルトの弾幕」は提供された原曲を可逆圧縮で収録し、タイトル・ボス・エンディングの音楽と効果音は本作用に合成しました。

ゲームは [TsukinoEngine](https://github.com/tsukinokun/TsukinoEngine) のシーン、入力割り当て、イベントバス、AssetManager、オーディオバス、スプライト描画・日本語フォントを使っています。エンジンはサブモジュールに固定しています。[使用バージョンのゲーム開発ガイド](https://github.com/tsukinokun/TsukinoEngine/blob/070c39357ba7ff83f8c89c95f6b0c5f7fdafbdff/GAMEDEV.md)
