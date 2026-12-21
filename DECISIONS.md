# DECISIONS — MSN070 Ambience

| 日付 | 決定 | 理由 | 代替案と却下理由 |
|---|---|---|---|

| 2026-12-18 | 名称は MSN070 Ambience（副題 Reverb）、Ms70、com.jpk.msn070（案・未承認。自動進行の指示により作成） | ノート初級7「リバーブ」に対応。既存と衝突なし（grep とインストール済みを確認） | Space：空間系EQ・Room Space Lab と紛らわしい。Depth：Spatial Reverb Engine の機能名。Send：DAW のセンドと紛れる |
| 2026-12-18 | 範囲は初級7の4要素（Send・Decay・Pre-delay・Low/High cut）。操作7項目＝Type・Mix・Decay・Pre-delay・Low cut・High cut・Bypass | ノートの順そのまま | Size/Damping/Width を出す：初級を超える |
| 2026-12-18 | DSP は jpk-lab-core 0.1.15 の RevCore.h（FDN）。畳み込みは使わない | 教材は Decay・Pre-delay・cut の因果が明確なこと。IR Fit Reverb と役割が重ならない | IR 畳み込み：権利・サイズ、既存製品と重複 |
| 2026-12-18 | 減衰時間・帯域割合・減衰カーブ・スペクトルは「設定のインパルス応答」から測る（実素材ではなく）。Wet/Dry のみ実素材で測る | 素材に依らず安定で、設定と結果が一対一になる。数値が決まっているので採点が再現できる | 実音の RT60 推定：素材依存で不安定 |
| 2026-12-18 | Mix の既定は 15％（Mix 0 は素通しのビット一致は保持）。センドバスなら 100％の案内を画面に表示 | 0 だと「効かない」と感じる。MSN050 は Drive 0 だが、リバーブは足す物 | 既定 0：初見で無音に感じる |
| 2026-12-18 | 7-1 の目標は Wet/Dry −12±3 dB（案の −14 から変更）。7-4 は Lows −28±4・Highs −14±3 | 校正：Mix 8〜15％で −12 に収まり、5スタイルすべてで答えが合格する値 | −14 のまま：Mix 9％前後でノブが敏感すぎる |
| 2026-12-18 | Type 切替は尾を切る（クロスフェードなし）。3型の Core は prepareToPlay で確保 | audio スレッドで確保しない。v0.1.0 は簡潔さ優先 | 2本同時に走らせクロスフェード：CPU 2倍。必要なら 0.2 以降 |
- 2026-12-18：Flat Instrument 画面へ移行（部品＝jpk-lab-core JpkFlat.h、仕様＝_design/jpk-component-spec-v1.md）。ヘルプは HelpBubble で全操作ラベルに出す（JA/EN・HELP 切替に従う）。旧画面は backups/flat_20261218 に退避。
| 2026-12-21 | VU を 300 ms 型に（表示のみ）。 | ユーザー要望（スペアナの挙動・VU の速さ・初期状態で作動） | APVTS 既定値の変更は保存済みセッションやレッスン開始値に影響するため不採用 |
