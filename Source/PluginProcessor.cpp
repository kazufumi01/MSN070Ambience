// Copyright (c) Johan Plus Kei, Kazufumi Nishida
#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

AmbienceProcessor::AmbienceProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    modeA = (int) jpk::lab::ModePrefs::startMode (wrapperType == wrapperType_Standalone);
    uiState.setProperty ("mode", modeA.load(), nullptr);
}

APVTS::ParameterLayout AmbienceProcessor::createLayout()
{
    using namespace juce;
    APVTS::ParameterLayout l;
    auto lab = [] (const char* u) { return AudioParameterFloatAttributes().withLabel (u); };
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { pid::type, 1 }, "Type", StringArray { "Room", "Plate", "Hall" }, 2));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { pid::mix, 1 }, "Mix", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 15.0f, lab ("%")));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { pid::decay, 1 }, "Decay", NormalisableRange<float> (0.2f, 8.0f, 0.01f, 0.45f), 1.4f, lab ("s")));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { pid::pre, 1 }, "Pre-delay", NormalisableRange<float> (0.0f, 200.0f, 1.0f, 0.5f), 20.0f, lab ("ms")));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { pid::low, 1 }, "Low cut", NormalisableRange<float> (20.0f, 1000.0f, 1.0f, 0.4f), 20.0f,
        AudioParameterFloatAttributes().withLabel ("Hz").withStringFromValueFunction ([] (float v, int) { return v <= 20.5f ? String ("Off") : String (juce::roundToInt (v)); })
                                       .withValueFromStringFunction ([] (const String& t) { return t.trim().equalsIgnoreCase ("off") ? 20.0f : t.getFloatValue(); })));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { pid::high, 1 }, "High cut", NormalisableRange<float> (1000.0f, 20000.0f, 1.0f, 0.4f), 20000.0f,
        AudioParameterFloatAttributes().withLabel ("Hz").withStringFromValueFunction ([] (float v, int) { return v >= 19990.0f ? String ("Off") : String (juce::roundToInt (v)); })
                                       .withValueFromStringFunction ([] (const String& t) { return t.trim().equalsIgnoreCase ("off") ? 20000.0f : t.getFloatValue(); })));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { pid::bypass, 1 }, "Bypass", false));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { pid::matchLvl, 1 }, "Match Level", true));
    return l;
}

bool AmbienceProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        && (l.getMainInputChannelSet() == juce::AudioChannelSet::stereo() || l.getMainInputChannelSet() == juce::AudioChannelSet::mono());
}

bool AmbienceProcessor::toolFree (const char* id) const
{
    if (isMyMix()) return true;
    const auto& m = mission(); const juce::String s (id);
    if (s == pid::type)  return m.freeType;
    if (s == pid::mix)   return m.freeMix;
    if (s == pid::decay) return m.freeDecay;
    if (s == pid::pre)   return m.freePre;
    if (s == pid::low)   return m.freeLow;
    if (s == pid::high)  return m.freeHigh;
    return true;
}

// the value the audio uses: in Lessons a locked tool is held at the mission value, whatever the host or the knob says
float AmbienceProcessor::effective (const char* id) const
{
    const float v = apvts.getRawParameterValue (id)->load();
    if (isMyMix()) return v;
    const auto& m = mission(); const juce::String s (id);
    if (s == pid::type  && ! m.freeType)  return (float) m.type;
    if (s == pid::mix   && ! m.freeMix)   return m.mix;
    if (s == pid::decay && ! m.freeDecay) return m.decay;
    if (s == pid::pre   && ! m.freePre)   return m.pre;
    if (s == pid::low   && ! m.freeLow)   return m.low;
    if (s == pid::high  && ! m.freeHigh)  return m.high;
    return v;
}

jpk::rev::Params AmbienceProcessor::currentParams() const
{
    jpk::rev::Params p;
    p.type = (jpk::rev::Type) juce::jlimit (0, 2, (int) std::lround (effective (pid::type)));
    p.mix = (double) effective (pid::mix) * 0.01; p.decay = (double) effective (pid::decay); p.preMs = (double) effective (pid::pre);
    p.lowHz = (double) effective (pid::low); p.highHz = (double) effective (pid::high);
    return p;
}

void AmbienceProcessor::computeDemoGains()
{
    // Demo level rule (DemoLevel.h): average -18 dBFS and peak -6 dBFS at most, per style and per stem combination used by the missions.
    for (int v = 0; v < StemSynth::kNumVariations; ++v)
    {
        synth.setVariation (v); synth.resetPosition();
        const int len = synth.loopLength();
        for (const auto& m : am::missions())
        {
            jpk::lab::demolevel::Meter dm (sr);
            float l[4], r[4];
            for (int i = 0; i < len; ++i)
            {
                synth.getSampleFrame (i, l, r);
                float sl = 0.0f, sr_ = 0.0f;
                for (int s = 0; s < 4; ++s) if (m.stems & (1u << s)) { sl += l[s]; sr_ += r[s]; }
                dm.push (sl, sr_);
            }
            demoGain[(size_t) v][m.stems] = dm.gain();
        }
    }
    synth.setVariation (getStyle()); synth.resetPosition();
}

void AmbienceProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    for (auto* v : { &vuOutL, &vuOutR, &vuInL, &vuInR }) v->prepare (sampleRate);
    sr = sampleRate;
    for (int t = 0; t < 3; ++t) { jpk::rev::Params p; p.type = (jpk::rev::Type) t; cores[(size_t) t] = std::make_unique<jpk::rev::Core> (sr); cores[(size_t) t]->setParams (p, true); }
    activeType = -1;
    wetMeter.reset(); window = {}; blocks.fill ({}); blockPos = 0; blockCount = 0;
    lm.prepare (sr);
    anIn.prepare (sr, 0.5); anOut.prepare (sr, 0.5);
    const int n = std::max (16, samplesPerBlock);
    inBuf.setSize (2, n); outBuf.setSize (2, n); demoBuf.setSize (2, n);
    monoIn.assign ((size_t) n, 0.0f); monoOut.assign ((size_t) n, 0.0f);
    synth.prepare (sr); synth.setVariation (getStyle());
    computeDemoGains();
    fade = 0.0f; bypassUsed = false; sinceReading = 0;
}

void AmbienceProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int nCh = buffer.getNumChannels();
    if (cores[0] == nullptr || n > inBuf.getNumSamples()) return;   // host sent a bigger block than announced: stay safe and pass through

    const bool lessons = ! isMyMix();
    {   // host transport (AUTO): the host starts playing -> stop the demo and listen to the track
        bool hp = false;
        if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) hp = pos->getIsPlaying();
        hostPlaying = hp;
        if (hp && ! hostWasPlaying.load() && lessons && autoSrc.load()) { playing = false; trackSrc = true; }
        hostWasPlaying = hp;
    }
    const bool useDemo = lessons && ! trackSrc.load();
    if (useDemo)
    {
        renderDemo (n);
        if (! playing.load() && fade <= 0.0f) { buffer.clear(); return; }
        for (int c = 0; c < 2; ++c) inBuf.copyFrom (c, 0, demoBuf, c, 0, n);
    }
    else
    {   // mono in is duplicated to both sides
        inBuf.copyFrom (0, 0, buffer, 0, 0, n);
        inBuf.copyFrom (1, 0, buffer, nCh > 1 ? 1 : 0, 0, n);
    }

    const bool bypass = apvts.getRawParameterValue (pid::bypass)->load() > 0.5f;
    if (lessons && bypass) bypassUsed = true;
    for (int c = 0; c < 2; ++c) outBuf.copyFrom (c, 0, inBuf, c, 0, n);
    if (! bypass)
    {
        const auto p = currentParams();
        const int t = (int) p.type;
        if (t != activeType) { cores[(size_t) t]->reset(); cores[(size_t) t]->setParams (p, true); activeType = t; }   // the 3 cores are built in prepareToPlay: no allocation here
        cores[(size_t) t]->setParams (p);
        cores[(size_t) t]->process (outBuf.getWritePointer (0), outBuf.getWritePointer (1), n);
    }
    else activeType = -1;

    pushLevels (n);
    sinceReading += n;
    if (sinceReading >= (int) (sr * 0.1))
    {
        sinceReading = 0;
        const auto s = wetMeter.take();
        window += s; window -= blocks[(size_t) blockPos]; blocks[(size_t) blockPos] = s; blockPos = (blockPos + 1) % 64;
        // (the ring holds 64 blocks ≈ 6.4 s; the oldest is dropped as the newest comes in)
        blockCount = std::min (64, blockCount + 1);
        Reading r; r.valid = window.valid() && ! bypass; r.wetDryDb = (float) window.wetDryDb();
        const juce::SpinLock::ScopedTryLockType tl (readLock);
        if (tl.isLocked()) lastReading = r;
    }

    if (compareHeld.load() && ! bypass && ! lessons)   // the input, brought to the loudness of the output so that "louder" does not win
    {
        lm.measure (outBuf, inBuf, 2, n);
        lm.apply (inBuf, 2, n, apvts.getRawParameterValue (pid::matchLvl)->load() > 0.5f);
        for (int c = 0; c < nCh; ++c) buffer.copyFrom (c, 0, inBuf, std::min (c, 1), 0, n);
    }
    else
        for (int c = 0; c < nCh; ++c) buffer.copyFrom (c, 0, outBuf, std::min (c, 1), 0, n);
}

static const std::initializer_list<const char*> kToolIds { pid::type, pid::mix, pid::decay, pid::pre, pid::low, pid::high, pid::bypass };

void AmbienceProcessor::pushLevels (int n)
{
    auto* il = inBuf.getReadPointer (0); auto* ir = inBuf.getReadPointer (1);
    auto* ol = outBuf.getReadPointer (0); auto* orr = outBuf.getReadPointer (1);
    const double kSlow = 1.0 - std::exp (-1.0 / (0.300 * sr));
    for (int i = 0; i < n; ++i)
    {
        const double pi = 0.5 * ((double) il[i] * il[i] + (double) ir[i] * ir[i]), po = 0.5 * ((double) ol[i] * ol[i] + (double) orr[i] * orr[i]);
        msIn += (pi - msIn) * kSlow; msOut += (po - msOut) * kSlow;
        vuInL.process (il[i]); vuInR.process (ir[i]); vuOutL.process (ol[i]); vuOutR.process (orr[i]);
        wetMeter.push (il[i], ol[i]); wetMeter.push (ir[i], orr[i]);
        monoIn[(size_t) i] = 0.5f * (il[i] + ir[i]); monoOut[(size_t) i] = 0.5f * (ol[i] + orr[i]);
    }
    anIn.push (monoIn.data(), n); anOut.push (monoOut.data(), n);
    auto toDb = [] (double ms) { return ms > 1.0e-9 ? (float) (10.0 * std::log10 (ms)) : -90.0f; };
    inRms.store (toDb (msIn)); outRms.store (toDb (msOut)); 
    auto vuDbOf = [] (const meter::VU& l, const meter::VU& r)
    {
        const double a = std::sqrt (0.5 * (l.value() * l.value() + r.value() * r.value()));
        return a > 3.2e-5 ? (float) (20.0 * std::log10 (a)) : -90.0f;
    };
    vuLevel.store (vuDbOf (vuOutL, vuOutR)); vuInLevel.store (vuDbOf (vuInL, vuInR));
}

// The reverb's own impulse response for the current shape (Type, Decay, Pre-delay, cuts; not Mix): decay time, band balance, curve, spectrum.
void AmbienceProcessor::refreshAnalysis() const
{
    const auto p = currentParams();
    const double key = (double) (int) p.type + 7.0 * p.decay + 131.0 * p.preMs + 1.0e3 * p.lowHz + 1.0e6 * p.highHz;
    if (key == anKey) return;
    anKey = key;
    an = jpk::rev::analyse (p);
    constexpr int order = 16; juce::dsp::FFT fft (order);
    std::vector<float> data ((size_t) 2 << order, 0.0f);
    for (int i = 0; i < (1 << order); ++i) data[(size_t) i] = an.head[(size_t) i] * (0.5f - 0.5f * std::cos (2.0f * juce::MathConstants<float>::pi * (float) i / (float) ((1 << order) - 1)));
    fft.performFrequencyOnlyForwardTransform (data.data());
    std::array<double, kBands> e {}; std::array<int, kBands> cnt {};
    for (int k = 1; k < (1 << (order - 1)); ++k)
    {
        const double f = (double) k * 48000.0 / (double) (1 << order);
        if (f < 20.0 || f > 20000.0) continue;
        const int b = juce::jlimit (0, kBands - 1, (int) (std::log (f / 20.0) / std::log (1000.0) * kBands));
        e[(size_t) b] += (double) data[(size_t) k] * data[(size_t) k]; ++cnt[(size_t) b];
    }
    double peak = 1.0e-30;
    for (int b = 0; b < kBands; ++b) { e[(size_t) b] = cnt[(size_t) b] > 0 ? e[(size_t) b] / cnt[(size_t) b] : 0.0; peak = std::max (peak, e[(size_t) b]); }
    for (int b = 0; b < kBands; ++b) irSpec[(size_t) b] = (float) std::max (-60.0, 10.0 * std::log10 (std::max (e[(size_t) b], 1.0e-30) / peak));
}

void AmbienceProcessor::resetTools()
{
    const auto& m = mission();
    auto put = [this] (const char* id, float plain) { if (auto* q = apvts.getParameter (id)) q->setValueNotifyingHost (q->convertTo0to1 (plain)); };
    put (pid::type, (float) m.type); put (pid::mix, m.mix); put (pid::decay, m.decay); put (pid::pre, m.pre); put (pid::low, m.low); put (pid::high, m.high);
    if (auto* q = apvts.getParameter (pid::bypass)) q->setValueNotifyingHost (0.0f);
    hints.reset(); hasJudged = judgedStale = revealed = false; judgePendingAt = 0.0; bypassUsed = false; resetPending = true;
}

void AmbienceProcessor::setMode (jpk::lab::Mode m)
{
    if (m == getMode()) return;
    compareHeld = false;
    if (m == jpk::lab::Mode::Lessons)
    {
        jpk::lab::MyMixSnapshot::save (apvts, uiState, kToolIds);
        modeA = 1; uiState.setProperty ("mode", 1, nullptr);
        resetTools();
    }
    else
    {
        modeA = 0; uiState.setProperty ("mode", 0, nullptr);
        playing = false; hasJudged = false;
        jpk::lab::MyMixSnapshot::restore (apvts, uiState);
    }
}

void AmbienceProcessor::setMission (int idx)
{
    idx = juce::jlimit (0, (int) am::missions().size() - 1, idx);
    uiState.setProperty ("mission", idx, nullptr); missionA = idx;
    resetTools();
}

void AmbienceProcessor::setStyle (int s)
{
    s = juce::jlimit (0, StemSynth::kNumVariations - 1, s);
    uiState.setProperty ("style", s, nullptr); styleA = s;
    resetTools();
}

void AmbienceProcessor::retry() { resetTools(); }

void AmbienceProcessor::openHint()
{
    if (! hints.canOpenMore()) return;
    progress.noteHints (mission().code, hints.openNext());
}

// ---- demo source (audio thread): the mission's stems at the Demo level (DemoLevel.h: average -18, peak -6 dBFS at most)
void AmbienceProcessor::renderDemo (int n)
{
    if (restartDemo.exchange (false) || resetPending.exchange (false) || synth.currentVariation() != styleA.load())
    {
        synth.setVariation (styleA.load()); synth.resetPosition(); wetMeter.reset(); window = {}; blocks.fill ({}); blockCount = 0; lm.reset(); fade = 0.0f;
        for (auto& c : cores) if (c != nullptr) c->reset();
        activeType = -1;
    }
    const unsigned mask = mission().stems;
    const float scale = demoGain[(size_t) styleA.load()][mask];
    const float step = 1.0f / (float) (0.020 * sr), tgt = playing.load() ? 1.0f : 0.0f;
    auto* dl = demoBuf.getWritePointer (0); auto* dr = demoBuf.getWritePointer (1);
    float l[4], r[4];
    for (int i = 0; i < n; ++i)
    {
        fade += juce::jlimit (-step, step, tgt - fade);
        synth.getSampleFrame (i, l, r);
        float sl = 0.0f, sr_ = 0.0f;
        for (int s = 0; s < 4; ++s) if (mask & (1u << s)) { sl += l[s]; sr_ += r[s]; }
        dl[i] = sl * scale * fade; dr[i] = sr_ * scale * fade;
    }
    if (playing.load() || fade > 0.0f) synth.advance (n);
}

jpk::lab::ScoreResult AmbienceProcessor::currentScore() const
{
    using namespace jpk::lab;
    const auto r = reading(); const auto& m = mission();
    const float s = toleranceScale (getLevel());
    const auto& a = analysis();
    std::vector<Criterion> c; bool valid = r.valid;
    for (const auto& g : m.goals)
    {
        Criterion k; k.name = g.name; k.unit = g.unit; k.reference = g.ref; k.tolerance = g.tol * s;
        switch (g.m)
        {
            case am::Metric::WetDry:   k.yours = r.wetDryDb; break;
            case am::Metric::Rt60:     k.yours = (float) a.rt60; break;
            case am::Metric::PreDelay: k.yours = (float) a.preMs; break;
            case am::Metric::LowBand:  k.yours = (float) a.lowDb; break;
            case am::Metric::HighBand: k.yours = (float) a.highDb; break;
        }
        c.push_back (k);
    }
    if (m.needsBypass)
    {
        Criterion k; k.name = { "Bypassで聴き比べた", "Compared with Bypass" }; k.unit = ""; k.reference = 1.0f; k.tolerance = 0.5f;
        k.yours = bypassUsed.load() ? 1.0f : 0.0f; c.push_back (k);
    }
    return ScoreResult::from (c, valid);
}

void AmbienceProcessor::judge()
{
    const auto sc = currentScore();
    judgePendingAt = 0.0;
    if (! sc.valid) { hasJudged = false; return; }
    judged = sc; hasJudged = true; judgedStale = false;
    if (judged.valid && judged.passed) progress.markPassed (mission().code);
}

std::vector<jpk::lab::GuideItem> AmbienceProcessor::guideItems() const
{
    using jpk::lab::GuideItem; using jpk::lab::Lamp; using T = jpk::lab::Text;
    std::vector<GuideItem> g;
    const auto r = reading(); const bool ok = r.valid;
    const float mix = apvts.getRawParameterValue (pid::mix)->load();
    const auto& a = analysis();
    auto num = [] (float v, int d, const char* u) { return juce::String (v, d) + (u[0] ? juce::String (" ") + u : juce::String()); };
    {   // reverb amount
        GuideItem it { T { "響きの量", "Reverb level" }, ok ? num (r.wetDryDb, 1, "dB") : juce::String(), Lamp::Off, {} };
        if (mix < 0.05f) it.reason = T { "Mix 0 は響きなしです", "Mix 0 means no reverb" };
        else if (ok)
        {
            if (r.wetDryDb > -7.0f)       { it.lamp = Lamp::Red;    it.reason = T { "響きが多すぎ。主役が奥に下がります", "Too much reverb: the lead sinks back" }; }
            else if (r.wetDryDb > -11.0f) { it.lamp = Lamp::Yellow; it.reason = T { "やや多め。Bypass と聴き比べる", "A bit much. Compare with Bypass" }; }
            else                          { it.lamp = Lamp::Green; }
        }
        g.push_back (it);
    }
    {   // decay
        GuideItem it { T { "減衰時間", "Decay time" }, num ((float) a.rt60, 2, "s"), Lamp::Off, {} };
        if (mix >= 0.05f)
        {
            if (a.rt60 > 3.5)      { it.lamp = Lamp::Red;    it.reason = T { "とても長い。次の音に響きがかぶって濁ります", "Very long: the tail smears the next sound" }; }
            else if (a.rt60 > 2.2) { it.lamp = Lamp::Yellow; it.reason = T { "長め。曲のテンポに合っているか確かめる", "Longish. Check it against the tempo" }; }
            else                   { it.lamp = Lamp::Green; }
        }
        g.push_back (it);
    }
    {   // lows and highs of the reverb
        GuideItem it { T { "響きの低域・高域", "Lows / highs of the reverb" }, num ((float) a.lowDb, 0, "") + " / " + num ((float) a.highDb, 0, "dB"), Lamp::Off, {} };
        if (mix >= 0.05f)
        {
            if (a.lowDb > -18.0)       { it.lamp = Lamp::Yellow; it.reason = T { "響きの低域がたまっています。Low cut を上げる", "Lows pile up in the reverb. Raise Low cut" }; }
            else if (a.highDb > -8.0)  { it.lamp = Lamp::Yellow; it.reason = T { "響きの高域が強め。サ行がシャリつくなら High cut を下げる", "Bright reverb. If S sounds fizz, lower High cut" }; }
            else                       { it.lamp = Lamp::Green; }
        }
        g.push_back (it);
    }
    return g;
}

void AmbienceProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    juce::ValueTree root ("MSN070Ambience");
    root.appendChild (apvts.copyState(), nullptr);
    root.appendChild (uiState.createCopy(), nullptr);
    if (auto xml = root.createXml()) copyXmlToBinary (*xml, dest);
}

void AmbienceProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr) return;
    auto root = juce::ValueTree::fromXml (*xml);
    auto p = root.getChildWithName (apvts.state.getType());
    if (p.isValid()) apvts.replaceState (p);
    auto ui = root.getChildWithName ("UI");
    if (ui.isValid()) uiState.copyPropertiesFrom (ui, nullptr);
    // My Mix is what a DAW session opens in (also when it was saved in Lessons: your values come back from the snapshot).
    const auto startMode = jpk::lab::ModePrefs::startMode (wrapperType == wrapperType_Standalone);
    modeA = (int) startMode; uiState.setProperty ("mode", (int) startMode, nullptr);
    compareHeld = false; playing = false; trackSrc = false;
    autoSrc = (bool) uiState.getProperty ("autoSrc", true);
    missionA = juce::jlimit (0, 3, (int) uiState.getProperty ("mission", 0));
    styleA = juce::jlimit (0, StemSynth::kNumVariations - 1, (int) uiState.getProperty ("style", 0));
    if (startMode == jpk::lab::Mode::MyMix) jpk::lab::MyMixSnapshot::restore (apvts, uiState);
    else if (! jpk::lab::MyMixSnapshot::has (uiState)) jpk::lab::MyMixSnapshot::save (apvts, uiState, kToolIds);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new AmbienceProcessor(); }
