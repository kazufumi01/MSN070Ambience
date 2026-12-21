# HANDOFF — 作業の現在地（MSN070 Ambience）

## 現在地（手動/AI更新欄）
- 2026-12-21 追記：版は CMakeLists.txt（+0.0.1 済）。VU を 300 ms 型に（表示のみ）。 ユーザー承認で commit・push・Release。DAW 実機と Windows 実機は未確認。
- 2026-12-20 追記（Claude）：v0.1.3（+0.0.1 済）。スタンドアローンでマイク入力が効かない問題の対策：CMake に MICROPHONE_PERMISSION_ENABLED/TEXT を追加、build.sh でスタンドアローンを ad-hoc 署名（未署名だと TCC が InvalidCode と判定し許可が出ない。MSN010 で解決を実機確認済み）。Mac ネイティブビルド・auval 合格・導入済み。この製品のスタンドアローンの実機入力は未確認。未コミット・push しない。
- 2026-12-18 追記（Claude）：画面を Flat Instrument 化（jpk-lab-core 0.1.18：HelpBubble＝ボタン・スイッチ名にもホバーヘルプ、TIME/TYPE 等のセグメント、LOCKED 表示）。SOURCE に DEMO/TRACK・AUTO（DAW 再生で TRACK へ。processor 側も対応）。バージョン 0.1.2（+0.0.1 済）。Mac ネイティブでビルド・test ALL OK・導入済み（auval 合格（2026-12-18, AU VALIDATION SUCCEEDED））。Ableton 実機（AUTO の再生検知）・Windows・Universal は未確認。コミット・push 未実施。旧エディタは ~/Developer/backups/flat_20261218/MSN070Ambience/（processor は変更後のコピー）。パラメーターID・プラグインコードは不変。
- 最終更新：2026-12-18（Claude）
- バージョン：0.1.0（新規製品。+0.0.1 は今後の変更から）／jpk-lab-core 0.1.15（RevCore.h 追加。ローカル未コミット。0.1.14 SatCore.h・0.1.13 も origin 未 push の別スレッド分）
- 状態：`./build.sh --native` 成功・AU/VST3 を ~/Library/Audio/Plug-Ins へ導入済み・auval 合格（Ms70 Jpkl）。`test/run.sh` ALL OK（全4ミッション×5スタイルで開始は不合格・答えは合格、デモ音量 ピーク −6.00／平均 −18.00 dBFS）。core の `bash tools/test_rev/run.sh` ALL OK。画面は test/shots.sh（docs/ に 2 枚）。
- 名称 Ambience・設計7項目は未承認（自動進行で作成）。9役割の議論と不採用意見は docs/DESIGN.md。
- 次にやること：ユーザー確認（名称・設計）→ DAW 実機で耳の確認（金属感・Type 切替・Wet/Dry の妥当性）→ packaging（MSN050 から複製済み・未検証）→ コミット・push は確認後
- 注意：コミット・push・リリースは毎回確認。Windows・DAW 実機・Universal ビルドは未確認。同じ core を触る別スレッドがあるので core の push 前に VERSION と git log を再確認。Type 切替は尾が切れる。

## 作業ログ（自動スナップショット・直近3件保持）
<!-- AUTO-SNAPSHOT-START -->
<!-- AUTO-SNAPSHOT-END -->
