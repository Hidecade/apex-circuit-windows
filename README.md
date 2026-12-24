# APEX CIRCUIT GP — Windows x64

Build 140 を基にした Windows 移植用の最小ソースです。ゲーム素材は別途必要です。公開リポジトリだけでコンパイルできますが、プレイには制作者の非公開パッケージが必要です。

## Windows で起動する

Windows 10 / 11 x64 で APEX-Windows-140.zip を展開し、ApexAssets と RuntimeNotices を同じ階層に置いたまま APEX140.exe を起動します。ウィンドウ表示はコマンドプロンプトで次を実行します。

    APEX140.exe --window

1人プレイの運転は方向キーまたは WASD。移植先で最初に素材の読み込みを確認するには、展開先の PowerShell で次を実行します。終了コード 0 が成功です。

    (Start-Process .\APEX140.exe -ArgumentList '--self-test' -Wait -PassThru).ExitCode

## ソースからビルドする

[LLVM-MinGW 20261215](https://github.com/mstorsjo/llvm-mingw/releases/tag/20261215) の Windows 用 UCRT x86_64 版を展開し、bin を PATH に追加します。Git とコマンドプロンプトを使います。

    git clone https://github.com/Hidecade/apex-circuit-windows.git
    cd apex-circuit-windows
    build.cmd

転送用 ZIP の ApexAssets と RuntimeNotices を dist 直下にコピーし、dist\APEX140.exe を起動します。素材や実行ファイルはコミットしないでください。

## 開発メモ

- desktop/windows/ApexCircuit.cpp が Win32、OpenGL、入力、音声の入口です。
- desktop/original/ApexCircuit.h が走行処理、ApexSurfaceTrail.h が路面の飛び散り処理です。
- tests の各 cpp は C++20 と -DAPEX_INDEPENDENT=1 で個別にコンパイルし、ApexAssets の親フォルダから実行します。
- Mac 上で Windows x64 向けクロスビルドと共通ロジックのテストを実施。Windows 実機の描画、音声、入力は要確認です。Apple 版の Metal UI や G923 のフォースフィードバックは移植対象外です。

第三者コードの表示と利用条件は Legal/RuntimeNotices を参照してください。独自コードと非公開素材について、この公開による追加のライセンス許諾はありません。

## Mac版をビルドする

Mac版はアクセス権のある開発者向けに、別の非公開リポジトリで管理しています。Apple Silicon Mac に Xcode と GitHub CLI を入れ、Xcode の初期設定を済ませてからターミナルで実行します。

    gh auth login
    gh repo clone Hidecade/apex-circuit-mac
    cd apex-circuit-mac
    ./build-mac.command
    open "$HOME/Library/Developer/Xcode/DerivedData/Hidecade-ApexCircuit-Mac/Build/Products/Release-maccatalyst/APEX CIRCUIT.app"

初回は非公開リリースから実行用素材を取得し、チェックサムを確認して展開します。非公開リポジトリへのアクセス権が必要です。素材はこの公開リポジトリに追加しないでください。
