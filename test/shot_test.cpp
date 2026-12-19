// Copyright (c) Johan Plus Kei, Kazufumi Nishida
// Renders the editor to PNG: My Mix, and Lessons 7-2 (judged), 7-4.
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"

static void run (AmbienceProcessor& p, double sec)
{
    juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer midi;
    for (int k = 0; k < (int) (sec * 48000 / 512); ++k)
    {
        if (p.isMyMix()) for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i)   // a kick-like input in My Mix
        { const double t = (double) ((k * 512 + i) % 24000) / 48000.0; b.setSample (c, i, (float) (0.8 * std::sin (2 * 3.14159265 * 60.0 * t) * std::exp (-t * 12.0) + 0.05 * std::sin (2 * 3.14159265 * 440.0 * t))); }
        else b.clear();
        p.processBlock (b, midi);
    }
}
static void setP (AmbienceProcessor& p, const char* id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
static void shot (AmbienceProcessor& p, const juce::File& f, int help = -1)
{
    AmbienceEditor ed (p); ed.setBounds (0, 0, AmbienceView::kW, AmbienceView::kH);
    ed.tickForSnapshot();
    if (help >= 0) ed.previewHelp (help);
    auto img = ed.createComponentSnapshot (ed.getLocalBounds(), true, 2.0f);
    f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File dir (juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "shots"));
    dir.createDirectory();
    auto& prefs = ZoomPrefs::file();
    const auto savedPassed = prefs.getValue ("MSN070Ambience.passed"), savedHints = prefs.getValue ("MSN070Ambience.hints");
    {
        AmbienceProcessor p; p.setPlayConfigDetails (2, 2, 48000.0, 512); p.prepareToPlay (48000.0, 512);
        p.setRole (7); setP (p, pid::mix, 25.0f); setP (p, pid::decay, 2.2f); setP (p, pid::low, 300.0f); setP (p, pid::high, 6000.0f);
        run (p, 8.0); shot (p, dir.getChildFile ("mymix.png"));
    }
    {
        AmbienceProcessor p; p.setPlayConfigDetails (2, 2, 48000.0, 512); p.prepareToPlay (48000.0, 512);
        p.setMode (jpk::lab::Mode::Lessons); p.setMission (1); p.setLevel (1); p.setPlaying (true);
        setP (p, pid::decay, 1.5f); run (p, 9.0); p.judge(); p.openHint();
        shot (p, dir.getChildFile ("lesson_7-2.png"));
        shot (p, dir.getChildFile ("help_match.png"), 1); shot (p, dir.getChildFile ("help_help.png"), 0); p.setJapanese (false); shot (p, dir.getChildFile ("help_knob_en.png"), 2); p.setJapanese (true);
        p.setMission (3); run (p, 9.0);
        shot (p, dir.getChildFile ("lesson_7-4.png"));
    }
    prefs.setValue ("MSN070Ambience.passed", savedPassed); prefs.setValue ("MSN070Ambience.hints", savedHints); prefs.saveIfNeeded();
    std::printf ("shots written to %s\n", dir.getFullPathName().toRawUTF8());
    return 0;
}
