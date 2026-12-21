// Offline-Test: lädt IRs, prüft Faltung gegen gerendertes IR, Export, State-Roundtrip, Library, Editor-Snapshot
#include <JuceHeader.h>
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"

using namespace juce;

static void setParam (IRBlendAudioProcessor& p, const String& id, float value)
{
    auto* prm = p.apvts.getParameter (id);
    prm->setValueNotifyingHost (prm->convertTo0to1 (value));
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    const File irDir (argc > 1 ? argv[1] : "/home/claude/testirs");
    const File outDir (argc > 2 ? argv[2] : "/home/claude/testout");
    outDir.createDirectory();
    int failures = 0;
    auto check = [&] (bool ok, const String& what) { std::cout << (ok ? "[OK]   " : "[FAIL] ") << what << std::endl; if (! ok) ++failures; };

    IRBlendAudioProcessor p;
    p.library.setRootFolder (irDir);
    check (p.library.size() == 5, "Library scan findet 5 Dateien (" + String (p.library.size()) + ")");
    check (p.library.getFiltered ({}, IRLibrary::Filter::all, true).size() == 4, "Duplikate ausblenden -> 4");
    check (p.library.getFiltered ("sm57", IRLibrary::Filter::all, false).size() == 2, "Suche 'sm57' -> 2");
    check (p.library.getFiltered ("greenback 421", IRLibrary::Filter::all, false).size() == 1, "Suche mit 2 Wörtern -> 1");

    check (p.loadSlotFile (0, irDir.getChildFile ("Celestion/V30_SM57_Cap.wav")), "Slot 1 laden");
    check (p.loadSlotFile (1, irDir.getChildFile ("Greenback/GB_SM57_Center.wav")), "Slot 2 laden (44.1k -> resample)");
    check (p.loadSlotFile (2, irDir.getChildFile ("Greenback/GB_MD421_Off.wav")), "Slot 3 laden (96k -> resample)");
    check (p.library.getFiltered ({}, IRLibrary::Filter::recent, false).size() == 3, "Zuletzt benutzt -> 3");

    setParam (p, "s1_low", 6.0f);
    setParam (p, "s2_lc", 120.0f);
    setParam (p, "s3_res", 8.0f);
    setParam (p, "s2_pan", -0.5f);
    setParam (p, "padX", 0.3f);
    setParam (p, "len", 200.0f);

    p.setPlayConfigDetails (2, 2, 48000.0, 512);
    p.prepareToPlay (48000.0, 512); // rendert IR synchron (Message-Thread)

    const auto w = p.getPadWeights();
    float sum = 0; for (auto x : w) sum += x;
    check (std::abs (sum - 1.0f) < 1e-4f && w[3] == 0.0f, "Pad-Gewichte normiert, leere Slots = 0 (" + String (w[0], 2) + "/" + String (w[1], 2) + "/" + String (w[2], 2) + ")");
    check (p.getRenderedMono().getNumSamples() == 9600, "IR-Länge 200 ms @48k = 9600");

    // Convolution lädt asynchron -> etwas warten und dann Impuls schicken
    Thread::sleep (300);
    AudioBuffer<float> buf (2, 512);
    MidiBuffer midi;
    for (int i = 0; i < 40; ++i) { buf.clear(); p.processBlock (buf, midi); Thread::sleep (10); }

    AudioBuffer<float> out (2, 512 * 24);
    for (int b = 0; b < 24; ++b)
    {
        buf.clear();
        if (b == 0) { buf.setSample (0, 0, 1.0f); buf.setSample (1, 0, 1.0f); }
        p.processBlock (buf, midi);
        out.copyFrom (0, b * 512, buf, 0, 0, 512);
        out.copyFrom (1, b * 512, buf, 1, 0, 512);
    }
    // Erwartet: Ausgabe = (L+R)/2 des gerenderten IR (Pan wirkt gegensätzlich -> Mono-Summe vergleichen)
    const auto& ref = p.getRenderedMono();
    double err = 0, energy = 0;
    for (int i = 0; i < ref.getNumSamples(); ++i)
    {
        const float o = 0.5f * (out.getSample (0, i) + out.getSample (1, i));
        err += (o - ref.getSample (0, i)) * (o - ref.getSample (0, i));
        energy += ref.getSample (0, i) * ref.getSample (0, i);
    }
    const double relErrDb = 10.0 * std::log10 (err / energy + 1e-20);
    check (relErrDb < -60.0, "Faltung == gerendertes IR (Fehler " + String (relErrDb, 1) + " dB)");
    check (out.getMagnitude (0, 0, out.getNumSamples()) != out.getMagnitude (1, 0, out.getNumSamples()), "Pan erzeugt Stereo-Unterschied");

    // Dynamic Speaker: lautes Signal verändert sich, ohne zu explodieren
    setParam (p, "dyn", 100.0f);
    for (int b = 0; b < 20; ++b)
    {
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < 512; ++i) buf.setSample (ch, i, 0.9f * std::sin ((b * 512 + i) * 0.02f));
        p.processBlock (buf, midi);
    }
    const float mag = buf.getMagnitude (0, 0, 512);
    check (std::isfinite (mag) && mag < 20.0f, "Dynamic Speaker stabil (Peak " + String (mag, 3) + ")");

    // Export
    String e;
    const auto exp = outDir.getChildFile ("blend_helix.wav");
    check (p.exportBlend (exp, exportPresets[3], e), "Export Helix-Preset " + e);
    {
        AudioFormatManager fm; fm.registerBasicFormats();
        std::unique_ptr<AudioFormatReader> r (fm.createReaderFor (exp));
        check (r != nullptr && r->lengthInSamples == 2048 && (int) r->sampleRate == 48000 && r->numChannels == 1 && r->bitsPerSample == 24,
               "Export-Datei 48k/2048/mono/24bit");
    }

    // State-Roundtrip (inkl. eingebetteter IR-Daten)
    MemoryBlock state;
    p.getStateInformation (state);
    IRBlendAudioProcessor p2;
    p2.setPlayConfigDetails (2, 2, 48000.0, 512);
    p2.setStateInformation (state.getData(), (int) state.getSize());
    p2.prepareToPlay (48000.0, 512);
    check (p2.slotHasIR (2) && p2.getSlotName (2) == "GB_MD421_Off", "State: Slots wiederhergestellt");
    check (std::abs (p2.apvts.getRawParameterValue ("s3_res")->load() - 8.0f) < 0.01f, "State: Parameter wiederhergestellt");
    double d = 0;
    for (int i = 0; i < ref.getNumSamples(); ++i) d += std::abs (ref.getSample (0, i) - p2.getRenderedMono().getSample (0, i));
    check (d < 1e-3, "State: identisches IR");
    check (state.getSize() < 2 * 1024 * 1024, "State-Größe " + String ((int) state.getSize() / 1024) + " KB");

    // Audition
    p.setAudition (true, irDir.getChildFile ("Celestion/V30_R121_Edge.wav"));
    p.prepareToPlay (48000.0, 512);
    check (p.isAuditioning() && p.getSlotRendered (0).getMagnitude (0, 0, 100) == 0.0f, "Audition umgeht Blend");
    p.setAudition (false, {});
    p.prepareToPlay (48000.0, 512);

    // Editor-Snapshot
    {
        p.selectedSlot = 2;
        std::unique_ptr<AudioProcessorEditor> ed (p.createEditor());
        ed->setSize (ed->getWidth(), ed->getHeight());
        for (int i = 0; i < 10; ++i) MessageManager::getInstance()->runDispatchLoopUntil (40);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
        FileOutputStream fos (outDir.getChildFile ("ui.png"));
        fos.setPosition (0); fos.truncate();
        PNGImageFormat().writeImageToStream (img, fos);
        check (img.isValid(), "Editor-Snapshot gespeichert");
    }

    std::cout << (failures == 0 ? "ALLE TESTS OK" : String (failures) + " FEHLER") << std::endl;
    return failures == 0 ? 0 : 1;
}
