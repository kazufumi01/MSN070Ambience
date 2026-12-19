# SPEC — MSN070 Ambience（Reverb）

設計の正本：docs/DESIGN.md（名称は案・未承認）。ここには実装に必要な現在の仕様だけを書く（経緯は DECISIONS.md）。

## 識別
- PRODUCT_NAME / PLUGIN_NAME：`MSN070 Ambience`　UI タイトル：`Mix Study Note 070 Ambience`（副題 Reverb）
- PLUGIN_CODE `Ms70`、MANUFACTURER `Jpkl`、BUNDLE_ID `com.jpk.msn070`、フォルダ `MSN070Ambience`
- 対応：Study Note 初級7「リバーブ」。範囲外：ディレイ（初級8）、中級・上級のリバーブ、IR 畳み込み

## DSP
- jpk-lab-core 0.1.15 の `jpk::rev::Core`（RevCore.h）。プリディレイ→入力拡散→8本 FDN（Hadamard、弱い揺れ、ループ内ダンピング）→ウェットに Low cut／High cut（各4次）→ドライに加算。Room／Plate／Hall。
- Mix 0 は素通し（ビット一致）。レイテンシ 0。Type 切替は尾を切る。3型の Core は prepareToPlay で確保。
- Mix 100％でウェット≒ドライ（Σh²≈1）。Decay は測定 RT60（T20×3）が設定と一致するよう補正。

## パラメータ（ID は追加のみ）
| ID | 範囲 | 既定 |
|---|---|---|
| type | Room / Plate / Hall | Hall |
| mix | 0…100 % | 15 |
| decay | 0.2…8 s | 1.4 |
| pre | 0…200 ms | 20 |
| low | 20…1000 Hz（20＝Off） | 20 |
| high | 1…20 kHz（20k＝Off） | 20000 |
| bypass | bool | off |
| matchLvl | bool | on |

## モード
- My Mix：DAW 入力にそのままかかる。ガイドランプ（響きの量・減衰時間・響きの低域/高域。閾値は仮）。
- Lessons：4ミッション（`Source/Missions.h`）。7-1 センド（Mix）／7-2 ディケイ（Decay）／7-3 プリディレイ／7-4 まとめ（Low・High cut、Bypass 必須）。固定ツールは音声側で固定。
- デモ音量：DemoLevel.h の規則（平均 −18 dBFS 以下・ピーク −6 dBFS 以下）。

## 読み取り・採点（許容は上級×1、中級×1.6、初級×2.5）
- Wet / Dry：出力−入力（響きだけ）÷入力のエネルギー比（dB、直近約6秒）
- Decay (RT60)・Pre-delay・Lows / Highs in reverb（200 Hz 以下／6 kHz 以上のエネルギー割合）：現在の設定のインパルス応答から測定（`jpk::rev::analyse`）
- 目標：7-1 Wet/Dry −12±3、7-2 RT60 1.4±0.3 s、7-3 Pre-delay 30±10 ms、7-4 Lows −28±4・Highs −14±3 dB（校正済み）

## 画面（1400×740、シリーズ共通配置）
左：学習カード／中央：スペクトル＋減衰カーブ＋帯域グラフ＋ツール（Type・Mix・Decay・Pre-delay・Low cut・High cut）／右：VU・読み取り・判定。数値の上下ドラッグで増減（Shift で細かく）。

## 未実装・未確認
DAW 実機の耳の確認、Windows、Universal ビルド、packaging の動作（雛形は複製・未検証）、波形表示、テンポ同期 Decay。
