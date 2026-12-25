# APEX CIRCUIT GP — Windows x64

Build 140 を基にした Windows 移植用の最小ソースです。ゲーム素材は別途必要です。公開リポジトリだけでコンパイルできますが、プレイには制作者の非公開パッケージが必要です。

## Windows で起動する

Windows 10 / 11 x64 で APEX-Windows-140.zip を展開し、ApexAssets と RuntimeNotices を同じ階層に置いたまま APEX140.exe を起動します。ウィンドウ表示はコマンドプロンプトで次を実行します。

    APEX140.exe --window

1人プレイの運転は方向キーまたは WASD。移植先で最初に素材の読み込みを確認するには、展開先の PowerShell で次を実行します。終了コード 0 が成功です。

    (Start-Process .\APEX140.exe -ArgumentList '--self-test' -Wait -PassThru).ExitCode

## G923 を2台使う

タイトルで **F8** を押し、**2** で2人対戦を選びます。起動時に設定画面を開く場合は次のコマンドも使えます。

    APEX140.exe --window --players 2 --wheel-setup

1. 左右のハンドルを順に動かし、対応するプレイヤーのメーターだけが反応することを確認します。**F7** で1Pと2Pを交換できます。**R** は未接続の割り当てを解除して再検索します。
2. **F5** で1P、**F6** で2Pを調整します。ハンドルを中央にして両ペダルを離す、右に希望の最大舵角まで回す、中央に戻してアクセルだけを踏み切る、アクセルを離してブレーキだけを踏み切る、の順に各位置で **Enter** を押します。F1向けの初期設定は左右各135度です。右に135度回して登録すれば同じ設定になります。
3. 両ペダルを離して READY を確認します。**Q** と **W** でそれぞれのAT・MTを切り替えます。MTでは右パドルでシフトアップ、左パドルでシフトダウンします。ボタン番号はG923の標準配列を想定しています。
4. **F8** で閉じ、タイトルで **Enter** を押します。1P、2Pの順にマシンを選択し、コースを決めます。キーボードだけで2人対戦を始める場合はタイトルで **2** を押します。1PはWASD、2Pは方向キーです。

WindowsのDirectInput機器IDで2台を区別します。設定ファイルは %APPDATA%\Hidecade\APEX CIRCUIT\wheels-v1.txt です。走行中に接続を失うとポーズします。再接続後は両ペダルを離し、入力を確認してから再開してください。フォースフィードバックのモーター制御は含みません。

## 描画と検証

Windows 版では OpenGL のダブルバッファを使い、分割画面も両プレイヤーの描画が終わってから1回だけ表示を切り替えます。通常は Windows の画面合成に合わせて待機し、60 Hz で同期できたフレームには追加のタイマー待機を入れません。走行計算は毎秒120回です。

表示の比較用に環境変数 APEX_VSYNC を指定できます。未指定または 1 は自動、0 はタイマーのみ、driver は OpenGL ドライバーの垂直同期です。ドライバーや画面構成により結果は変わります。

走行画面の輪郭を滑らかにする処理はHUDの描画前に行います。負荷が続いた場合は遠方車両の詳細度を調整し、この処理を一時停止します。1画面あたり420万画素を超える場合も省略します。比較時は環境変数 APEX_NO_AA=1 で無効にできます。

--self-test は模擬入力による2人分の操舵、ペダル、シフト、割り当て、設定の復元、切断処理を検査します。USB実機の動作は F8 画面と実走で別途確認してください。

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
- Mac 上で Windows x64 向けクロスビルドと共通ロジックのテストを実施。Windows版では G923 2台の実機確認が必要です。Apple 版の Metal UI や G923 のフォースフィードバックは移植対象外です。

第三者コードの表示と利用条件は Legal/RuntimeNotices を参照してください。独自コードと非公開素材について、この公開による追加のライセンス許諾はありません。

## Mac版をビルドする

Mac版はアクセス権のある開発者向けに、別の非公開リポジトリで管理しています。Apple Silicon Mac に Xcode と GitHub CLI を入れ、Xcode の初期設定を済ませてからターミナルで実行します。

    gh auth login
    gh repo clone Hidecade/apex-circuit-mac
    cd apex-circuit-mac
    ./build-mac.command
    open "$HOME/Library/Developer/Xcode/DerivedData/Hidecade-ApexCircuit-Mac/Build/Products/Release-maccatalyst/APEX CIRCUIT.app"

初回は非公開リリースから実行用素材を取得し、チェックサムを確認して展開します。非公開リポジトリへのアクセス権が必要です。素材はこの公開リポジトリに追加しないでください。

## Mac での開発引き継ぎ（Windows Build 140）

このリポジトリは Windows 実装の参照用です。Mac 版の作業ツリーとは別のディレクトリに取得してください。Mac 版の起動方法は上記を参照してください。

    gh repo clone Hidecade/apex-circuit-windows windows-reference
    cd windows-reference
    git log -1 --oneline
    git diff --stat 37294cb HEAD
    git diff 37294cb HEAD -- desktop/original

両リポジトリを比較して必要な変更だけを移植します。Windows のコードには Win32・DirectInput・XInput・WIC・OpenGL 依存があり、Mac 版はそのままではビルドできません。

| 機能 | Windows で参照するファイル |
| --- | --- |
| 走行・衝突・人間だけのレース | desktop/original/ApexCircuit.h |
| フェンス・タイヤガード・路側の処理 | desktop/original/CourseBoundarySafety.h |
| 大会データ、チーム分け、保存 | desktop/windows/FamilyGP.h |
| 大会の進行、アシスト、テスト | desktop/windows/FamilyControl.inc |
| 顔画像の読み込み、選手選択、結果一覧 | desktop/windows/FamilyView.inc |
| 描画、色調、樹木 | desktop/windows/CourseEffects.h、ParkTrees.h |
| G923、2台の割り当て、調整 | desktop/windows/WindowsWheels.h |
| タイトル、入力、音声、コース生成、Dual FHD、フレーム制御 | desktop/windows/ApexCircuit.cpp |

### 家族大会の仕様と確認手順

- FAMILY GP で1〜13人を登録。1人だけでも開始でき、予選中は後から参加者を追加できます。予選は BEGINNER で3周、1P または2P、CPU なしで車同士の接触なし。PRO は補助なし、BEGINNER は軽いブレーキ補助あり。
- 完走ごとに3周の記録を保存。RESULTS から再挑戦、最速ラップの確定、棄権を選択します。全員の処理が終わり、2人以上が確定したらチーム発表。タイムが近い人をペアにし、両チームのタイム差を抑えます。奇数の場合は最後の完全なペアの遅い側がもう1回走ります。
- 対抗戦は各3周。勝者10点、2位5点、単独最速ラップに1点。選手交代リレーは未実装です。
- 顔画像はローカルの ApexAssets/FamilyGP/0.png から 12.png、表示名は ApexAssets/family.names の各行です。ID は配列順なので順番を維持します。大会記録は Windows の %APPDATA%/Hidecade/APEX CIRCUIT/FamilyGP.dat に保存されます。写真、氏名、成績、ゲーム素材、実行ファイルは公開対象外です。
- Windows の確認用コマンドは APEX140.exe --self-test と APEX140.exe --family-check --window --seconds 1 --capture review です。後者はテストデータの画面を保存するため、出力先は非公開にしてください。実機での2台同時操作と全コースでの60FPS維持は別途確認してください。
