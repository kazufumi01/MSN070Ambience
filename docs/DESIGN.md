# MSN070 Ambience（Reverb）設計文書（案・自動進行で作成。確認は後でまとめて）

作成：2026-12-18 / 対応：Mix Study Note 初級7「リバーブ」（Send・Decay・Pre-delay・Low cut／High cut）
名称は案です（承認待ち）。コミット・push・リリースは未実施。

## 1. 設計7項目（案）
1. 範囲：初級7の4要素（センド量・ディケイ・プリディレイ・Low/High cut）。範囲外：ディレイ（初級8）、中級6のリバーブ構造、IR/畳み込み（jpk-reverb-core・IR Fit が担当）
2. 名称：MSN070 Ambience（副題 Reverb）、Ms70 / com.jpk.msn070
3. DSP：jpk-lab-core 0.1.15 の RevCore.h（8本FDN・Room/Plate/Hall・ウェットに Low/High cut）
4. 操作：Type / Mix / Decay / Pre-delay / Low cut / High cut / Bypass（7項目）。数値は上下ドラッグで増減
5. 読み取り（結果で採点）：Wet/Dry、Decay(RT60)、Pre-delay、Lows/Highs in reverb。減衰時間・帯域は同じ DSP のインパルス応答から測定
6. ミッション4件：7-1 センド / 7-2 ディケイ / 7-3 プリディレイ / 7-4 Low・High cut（Bypass 必須）。数値は校正済み（test/proc_test.cpp、全5スタイルで開始は不合格・答えは合格）
7. 画面：シリーズ共通配置（左カード／中央スペクトル＋減衰カーブ＋帯域グラフ＋ツール／右 VU・読み取り・判定）。デモ音量は平均 −18／ピーク −6 dBFS の厳しいほう

## 2. 9役割の議論（要点）
- Audio Engineering：リバーブは内部の損失で聴感の RT60 が変わる。設定値でなく**測定値**を判定に使う（FDN の T20×3 が設定と±3%で一致するよう補正）。Mix 0 はビット一致で素通し。
- Educational Designer：ノートの順（Send→Decay→Pre-delay→cut）をそのままミッション化。1ミッション1ツールで、他は固定。
- UI/Interaction：MSN050 と同じ場所に置く。Type は3ボタン、ノブ5個。減衰カーブに「元の音の針・プリディレイの隙間・RT60の線」を描き、目で数値と音がつながるようにする。
- Visual Designer：既存の LabTexture・配色を流用（新素材は作らない）。減衰カーブは棒グラフ（残響の粒感）。
- Product & Gear Research：市販リバーブ（Pro-R 2、Valhalla 系、Lexicon 系）の共通ノブは Decay・Pre-delay・Size・Damping/EQ・Mix。教材には Size・Damping を出さず、Type（Room/Plate/Hall）と Low/High cut に集約（※市販製品の画面仕様は今回未調査。一般的な構成としての記述で、出典付き調査は未実施）。
- Beginner Student：「Mix」と「センド」の違いで迷う → 画面とヘルプに「センドバスなら Mix 100％、インサートなら 10〜25％」を明記。Mix の既定値は 15％（0 だと「壊れている」と感じる）。
- DSP/Software Architect：3 型の Core を prepareToPlay で確保し、audio スレッドで確保しない。ウェット正規化は Σh²≈1（Mix 100％でウェット≒ドライ）。
- Critical Reviewer：①測定がインパルス基準で、実素材（密な音）の聴感と一致する保証はない → 耳の確認は未実施と明記。②FDN 型は金属的な響きが出うる → 揺れと拡散で抑えたが耳では未確認。③Type 切替は尾を切る（クロスフェードなし）。
- Product Director：v0.1.0 は上記を許容して出し、残りは確認後。

## 3. 不採用にした意見
- 畳み込み（IR）で実在の部屋：権利・サイズの問題と、既に IR Fit Reverb がある（Reviewer・Director）
- Size／Damping／Width／ER 量を出す：初級の4要素を超える（Educational）→中級以降の別製品へ
- テンポ同期の Decay（拍数指定）：DAW のテンポ取得に依存、v0.1.0 では見送り（Architect）
- 名称案：Space（「空間系 EQ」と紛らわしい／Room Space Lab と衝突）、Depth（Spatial Reverb Engine の機能名）、Send（DAW のセンドと紛れる）→ Ambience を採用

## 4. 未確認
DAW 実機での耳の確認（響きの質感・金属感）、Windows、Universal ビルド、packaging の動作、波形表示なし。
