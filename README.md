# 零番街の電子雨

`district-zero-rain` は、TsukinoEngine を使ったサイバーパンク弾幕シューティングの開発リポジトリです。最初のシーンではライトに照らされた床と立方体を表示します。

## Windows でビルドして起動する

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

ゲームの起動処理と最初のシーンは [src/main.cpp](src/main.cpp) にあります。編集後は `.\build.cmd` で差分をビルドできます。実行時のログは、リポジトリのルートから起動すると `Logs/Tsukino.log` に出ます。

エンジンは [TsukinoEngine](https://github.com/tsukinokun/TsukinoEngine) をサブモジュールとして固定しています。シーンやコンポーネントの使い方は [エンジン付属のゲーム開発ガイド](External/TsukinoEngine/GAMEDEV.md) を参照してください。
