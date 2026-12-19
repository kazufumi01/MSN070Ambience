// Copyright (c) Johan Plus Kei, Kazufumi Nishida
#pragma once
#include "LabMission.h"
#include <array>
#include <vector>

// MSN070 Ambience: the 4 missions of v0.1 (Study Note beginner 7 "Reverb": Send, Decay, Pre-delay, Low cut / High cut).
// All numbers are PROVISIONAL until calibrated on the demo loops (test/proc_test.cpp "Calibration").
// Tolerances are the "advanced" ones; jpk::lab::toleranceScale() widens them for intermediate and beginner.
namespace am
{
using jpk::lab::Text;

enum class Metric { WetDry, Rt60, PreDelay, LowBand, HighBand };

struct Goal { Metric m; Text name; const char* unit; float ref, tol; int decimals; };

struct Mission
{
    const char* code;
    Text title, task;
    unsigned stems;                       // bit mask of StemSynth stems (0 kick, 1 bass, 2 snare+shaker, 3 lead)
    bool freeType, freeMix, freeDecay, freePre, freeLow, freeHigh;
    int type; float mix, decay, pre, low, high;   // start values (also the locked values)
    bool needsBypass;
    std::vector<Goal> goals;
    std::array<Text, 3> hints;
};

inline const std::array<Mission, 4>& missions()
{
    using M = Metric;
    static const std::array<Mission, 4> t { {
        { "7-1", { "センド：少しずつ送る", "Send: a little at a time" },
          { "リードにリバーブを送ります。Mix（センド量）だけを動かし、響きがリードの約 −12 dB（響き÷元の音）になるまで下げる。あるのが分かる所から少し戻す。", "Send the lead to the reverb. Move Mix only, until the reverb sits about −12 dB below the dry sound (reverb ÷ dry). Stop just past where you can hear it." },
          1u << 3, false, true, false, false, false, false, 1, 70.0f, 1.4f, 20.0f, 20.0f, 20000.0f, false,
          { { M::WetDry, { "響きの量（響き÷元の音）", "Reverb level (reverb ÷ dry)" }, "dB", -12.0f, 3.0f, 1 } },
          { { { "Mix は、リバーブに送る量です。0 で響きなし。右の「Wet / Dry」の数字が、響きの量です。", "Mix is how much goes to the reverb. 0 = no reverb. The \"Wet / Dry\" reading on the right is the amount of reverb." },
              { "最初は多すぎます。リードが奥に引っ込む手前まで下げる。Bypass と聴き比べる。", "It starts too loud. Bring it down until the lead stops sinking back. Compare with Bypass." },
              { "Mix 8〜15 % あたりから探す。", "Try Mix 8 to 15 %." } } } },
        { "7-2", { "ディケイ：テンポに合わせる", "Decay: fit the tempo" },
          { "響きが長すぎて、次のフレーズにかぶっています。Decay だけを動かし、測った減衰時間（RT60）を約 1.4 秒（92 BPM の半小節前後）にする。", "The tail is so long that it runs into the next phrase. Move Decay only, until the measured decay time (RT60) is about 1.4 s (half a bar at 92 BPM)." },
          1u << 3, false, false, true, false, false, false, 1, 20.0f, 3.5f, 20.0f, 20.0f, 20000.0f, false,
          { { M::Rt60, { "減衰時間（RT60、測定）", "Decay time (RT60, measured)" }, "s", 1.4f, 0.3f, 2 } },
          { { { "Decay は、響きが消えるまでの時間です。長いと次の言葉に響きがかぶって濁ります。", "Decay is how long the tail takes to die. Too long and it smears the next word." },
              { "右の減衰カーブで、赤い線（RT60）が次のフレーズの始まる前に来るようにする。", "In the decay curve on the right, the RT60 line should land before the next phrase starts." },
              { "Decay 1.2〜1.6 s を試す。", "Try Decay 1.2 to 1.6 s." } } } },
        { "7-3", { "プリディレイ：主役を前に残す", "Pre-delay: keep the lead in front" },
          { "リードの響きが元の音にくっついて、歌が奥に下がっています。Pre-delay だけを動かし、元の音と響きの間に約 30 ms の隙間をつくる。", "The reverb is glued to the lead and pushes it back. Move Pre-delay only, to leave a gap of about 30 ms between the dry sound and the reverb." },
          1u << 3, false, false, false, true, false, false, 1, 20.0f, 1.4f, 0.0f, 20.0f, 20000.0f, false,
          { { M::PreDelay, { "プリディレイ（元の音と響きの隙間）", "Pre-delay (gap before the reverb)" }, "ms", 30.0f, 10.0f, 0 } },
          { { { "Pre-delay は、元の音のあと、響きが始まるまでの待ち時間です。", "Pre-delay is the wait between the dry sound and the start of the reverb." },
              { "0 ms と 30 ms を聴き比べる。0 では歌が奥に下がり、30 ms では歌は前、響きは後ろに分かれる。", "Compare 0 ms with 30 ms. At 0 the voice sinks back; at 30 ms the voice stays in front and the reverb sits behind it." },
              { "Pre-delay 20〜40 ms あたりから探す。", "Try Pre-delay 20 to 40 ms." } } } },
        { "7-4", { "まとめ：響きを濁らせない", "Wrap-up: keep the reverb clean" },
          { "ベースとスネアも同じリバーブに入っています。Low cut と High cut だけを動かし、響きの低域（200 Hz 以下）と高域（6 kHz 以上）を削って、響きのモヤとシャリつきを取る。Bypass と聴き比べる。", "Bass and snare feed the same reverb. Move Low cut and High cut only, to trim the lows (below 200 Hz) and the highs (above 6 kHz) of the reverb, and remove the haze and the fizz. Compare with Bypass." },
          (1u << 1) | (1u << 2) | (1u << 3), false, false, false, false, true, true, 2, 20.0f, 1.8f, 30.0f, 20.0f, 20000.0f, true,
          { { M::LowBand, { "響きの低域（200 Hz 以下）の割合", "Lows in the reverb (below 200 Hz)" }, "dB", -28.0f, 4.0f, 1 }, { M::HighBand, { "響きの高域（6 kHz 以上）の割合", "Highs in the reverb (above 6 kHz)" }, "dB", -14.0f, 3.0f, 1 } },
          { { { "響きの低音はたまると濁り、高音は「サ行」をシャリつかせます。右下のグラフで、響きの帯域の形を見る。", "Lows in the reverb pile up into mud, highs make the S sounds fizz. Watch the shape of the reverb band in the lower right graph." },
              { "Low cut を上げ、High cut を下げながら、Bypass と聴き比べる。削りすぎると響きが痩せる。", "Raise Low cut, lower High cut, and compare with Bypass. Too much makes the reverb thin." },
              { "Low cut 300 Hz、High cut 6 kHz あたりから探す。", "Try Low cut 300 Hz and High cut 6 kHz." } } } },
    } };
    return t;
}
inline Text answerAt (int i)
{
    static const Text a[4] {
        { "例：Mix 8〜15 %。", "Example: Mix 8 to 15 %." },
        { "例：Decay 1.2〜1.6 s。", "Example: Decay 1.2 to 1.6 s." },
        { "例：Pre-delay 20〜40 ms。", "Example: Pre-delay 20 to 40 ms." },
        { "例：Low cut 300 Hz、High cut 6 kHz。", "Example: Low cut 300 Hz, High cut 6 kHz." } };
    return a[(size_t) juce::jlimit (0, 3, i)];
}
// Flat Instrument: one line per step (** = bold: the control name), and the English short name for the lesson selector.
struct Steps { std::array<Text, 4> s; };
inline const Steps& stepsAt (int i)
{
    static const Steps t[4] {
        { { { { "**Mix** だけを動かす", "Move **MIX** only" },
               { "響き÷元の音を −12 dB 前後に", "Reverb ÷ dry about −12 dB" },
               { "**BYPASS** と聴き比べる", "Compare with **BYPASS**" },
               { "**JUDGE** を押す", "Press **JUDGE**" } } } },
        { { { { "**DECAY** だけを動かす", "Move **DECAY** only" },
               { "**RT60** を 1.4 秒前後に", "Bring **RT60** to about 1.4 s" },
               { "減衰カーブで次のフレーズ前に消える", "The tail dies before the next phrase" },
               { "**JUDGE** を押す", "Press **JUDGE**" } } } },
        { { { { "**PRE-DELAY** だけを動かす", "Move **PRE-DELAY** only" },
               { "元の音と響きの隙間を約 30 ms に", "Gap about 30 ms" },
               { "**BYPASS** と聴き比べる", "Compare with **BYPASS**" },
               { "**JUDGE** を押す", "Press **JUDGE**" } } } },
        { { { { "**LOW CUT** と **HIGH CUT** だけを動かす", "Move **LOW CUT** and **HIGH CUT** only" },
               { "低域のモヤと高域のシャリを削る", "Trim the mud and the fizz" },
               { "**BYPASS** と聴き比べる", "Compare with **BYPASS**" },
               { "**JUDGE** を押す", "Press **JUDGE**" } } } }
    };
    return t[juce::jlimit (0, 3, i)];
}
inline const char* shortName (int i)
{
    static const char* n[4] { "SEND / MIX", "DECAY / TEMPO", "PRE-DELAY", "LOW CUT / HIGH CUT" };
    return n[juce::jlimit (0, 3, i)];
}
inline const Mission& missionAt (int i) { return missions()[(size_t) juce::jlimit (0, (int) missions().size() - 1, i)]; }
}
