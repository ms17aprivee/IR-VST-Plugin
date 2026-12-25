#pragma once
#include <JuceHeader.h>
#include "IRDsp.h"
#include "IRLibrary.h"

namespace IDs
{
    constexpr int numSlots = 5;
    inline juce::String slot (int i, const char* name) { return "s" + juce::String (i + 1) + "_" + name; }
}

struct ExportPreset
{
    const char* name;
    double sampleRate;
    int length;
};

// Gängige Ziel-Formate. Bitte im Handbuch des jeweiligen Geräts gegenprüfen.
static const ExportPreset exportPresets[] =
{
    { "Generisch 48 kHz / 1024 Samples",           48000.0, 1024 },
    { "Generisch 48 kHz / 2048 Samples",           48000.0, 2048 },
    { "Generisch 44.1 kHz / 1024 Samples",         44100.0, 1024 },
    { "Line 6 Helix / HX (48 kHz / 2048)",         48000.0, 2048 },
    { "Neural DSP Quad Cortex (48 kHz / 2048)",    48000.0, 2048 },
    { "Fractal Axe-Fx III / FM9 (48 kHz / 8192)",  48000.0, 8192 },
    { "Hi-Res 96 kHz / 4096 Samples",              96000.0, 4096 },
};

class IRBlendAudioProcessor : public juce::AudioProcessor,
                              private juce::AudioProcessorValueTreeState::Listener,
                              private juce::Timer
{
public:
    IRBlendAudioProcessor();
    ~IRBlendAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 1.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==========================================================================
    juce::AudioProcessorValueTreeState apvts;
    juce::SharedResourcePointer<IRLibrary> library;
    int selectedSlot = 0;

    bool loadSlotFile (int slot, const juce::File& file, bool switchOn = true);

    // Presets (Einstellungen + eingebettete IR-Daten als .irbpreset)
    static juce::File getPresetFolder();
    bool savePreset (const juce::File& file);
    bool loadPreset (const juce::File& file);
    void initialiseAll();
    juce::String getPresetName() const { return presetName; }
    void clearSlot (int slot);
    juce::String getSlotName (int slot) const      { return slots[(size_t) slot].name; }
    bool slotHasIR (int slot) const                 { return slots[(size_t) slot].raw.getNumSamples() > 0; }

    void setAudition (bool shouldAudition, const juce::File& file);
    bool isAuditioning() const                      { return auditionOn; }

    bool exportBlend (const juce::File& dest, const ExportPreset& preset, juce::String& error);

    // Automatische Phasenausrichtung aller aktiven Slots an refSlot (setzt Phase Shift + Polarität)
    juce::String autoAlign (int refSlot);

    std::array<float, IDs::numSlots> getPadWeights() const;

    // Anzeige-Daten (nur Message-Thread)
    const juce::AudioBuffer<float>& getRenderedMono() const   { return renderedMono; }
    const juce::AudioBuffer<float>& getSlotRendered (int i) const { return slotRendered[(size_t) i]; }
    double getRenderRate() const                       { return renderRate; }
    int getRenderCounter() const                       { return renderCounter; }
    SlotSettings getSlotEq (int i) const { auto s = getSlotSettings (i, 1.0f); s.gain = 1.0f; s.pan = 0.0f; s.delayMs = 0.0f; s.invert = false; return s; }
    float getDynAmount() const                         { return pDyn->load() * 0.01f; }
    float getDynExcursion() const                      { return dynSpeaker.getExcursion(); }
    float takeOutputPeak()                             { return outPeak.exchange (0.0f); } // für die CLIP-Anzeige

    // Datei laden (mono, energienormalisiert)
    bool readIRFile (const juce::File& f, juce::AudioBuffer<float>& out, double& rate);

private:
    struct SlotData
    {
        juce::File file;
        juce::String name;
        juce::AudioBuffer<float> raw;       // Original (mono, normalisiert)
        double rawRate = 48000.0;
        juce::AudioBuffer<float> resampled; // Cache in Render-Samplerate
        double resampledRate = 0.0;

        void clear() { file = juce::File(); name = juce::String(); raw.setSize (0, 0); resampled.setSize (0, 0); resampledRate = 0; }
        const juce::AudioBuffer<float>& at (double rate)
        {
            if (std::abs (resampledRate - rate) > 0.5)
            {
                resampled = IRDsp::resampleMono (raw, rawRate, rate);
                resampledRate = rate;
            }
            return resampled;
        }
    };

    struct SlotParams
    {
        std::atomic<float> *on, *level, *pan, *pol, *delay, *lc, *hc, *low, *midf, *mid, *high, *resf, *res, *lowf, *highf, *midq, *mid2f, *mid2, *mid2q, *mid3f, *mid3, *mid3q, *resq, *lcs, *hcs;
    };

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    std::unique_ptr<juce::XmlElement> createStateXml();
    bool restoreStateXml (const juce::XmlElement& xml);
    juce::String presetName;
    void parameterChanged (const juce::String&, float) override { dirty = true; }
    void timerCallback() override;
    void rebuild();
    SlotSettings getSlotSettings (int i, float weight) const;
    juce::AudioBuffer<float> renderBlendMono (double rate, int len);

    std::array<SlotData, IDs::numSlots> slots;
    std::array<SlotParams, IDs::numSlots> sp {};
    SlotData audition;
    bool auditionOn = false;

    std::atomic<float> *pIn = nullptr, *pOut = nullptr, *pMix = nullptr, *pDyn = nullptr,
                       *pLen = nullptr, *pPadX = nullptr, *pPadY = nullptr, *pPadMode = nullptr;

    juce::AudioFormatManager formatManager;
    juce::dsp::Convolution convolution;
    DynamicSpeaker dynSpeaker;
    juce::AudioBuffer<float> work, dry;
    float lastIn = 1.0f, lastOut = 1.0f, lastMix = 1.0f;
    int maxBlockSize = 512;
    std::atomic<float> outPeak { 0.0f };
    void processChunk (juce::AudioBuffer<float>& buffer, int start, int n);
    std::atomic<bool> hasIR { false };
    std::atomic<bool> dirty { true };

    std::atomic<double> currentRate { 0.0 };
    double renderRate = 48000.0;
    int renderCounter = 0;
    juce::AudioBuffer<float> renderedMono;
    std::array<juce::AudioBuffer<float>, IDs::numSlots> slotRendered;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (IRBlendAudioProcessor)
};
