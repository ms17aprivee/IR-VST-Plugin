#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

//==============================================================================
static NormalisableRange<float> freqRange (float lo, float hi, float centre)
{
    NormalisableRange<float> r (lo, hi, 1.0f);
    r.setSkewForCentre (centre);
    return r;
}

AudioProcessorValueTreeState::ParameterLayout IRBlendAudioProcessor::createLayout()
{
    AudioProcessorValueTreeState::ParameterLayout l;
    auto dB  = AudioParameterFloatAttributes().withLabel ("dB")
                 .withStringFromValueFunction ([] (float v, int) { return (v > 0.05f ? "+" : "") + String (v, 1) + " dB"; });
    auto Hz  = AudioParameterFloatAttributes().withLabel ("Hz")
                 .withStringFromValueFunction ([] (float v, int)
                 {
                     if (v <= 20.5f || v >= 19950.0f) return String ("Off");
                     return v >= 1000.0f ? String (v / 1000.0f, 2) + " kHz" : String (roundToInt (v)) + " Hz";
                 });
    auto pct = AudioParameterFloatAttributes().withLabel ("%")
                 .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + " %"; });
    auto ms  = AudioParameterFloatAttributes().withLabel ("ms")
                 .withStringFromValueFunction ([] (float v, int) { return String (v, v < 10.0f ? 2 : 0) + " ms"; });
    auto panA = AudioParameterFloatAttributes()
                 .withStringFromValueFunction ([] (float v, int)
                 {
                     if (std::abs (v) < 0.005f) return String ("C");
                     return String (roundToInt (std::abs (v) * 100.0f)) + (v < 0 ? " L" : " R");
                 });

    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "in", 1 },  "Input",  NormalisableRange<float> (-24.f, 24.f, 0.1f), 0.f, dB));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "out", 1 }, "Output", NormalisableRange<float> (-24.f, 24.f, 0.1f), 0.f, dB));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "mix", 1 }, "Mix",    NormalisableRange<float> (0.f, 100.f, 0.1f), 100.f, pct));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "dyn", 1 }, "Dynamic Speaker", NormalisableRange<float> (0.f, 100.f, 0.1f), 0.f, pct));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "len", 1 }, "IR Length",
                                                  freqRange (20.f, 1000.f, 200.f), 300.f, ms));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "padX", 1 }, "Blend X", NormalisableRange<float> (0.f, 1.f), 0.5f));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "padY", 1 }, "Blend Y", NormalisableRange<float> (0.f, 1.f), 0.5f));
    l.add (std::make_unique<AudioParameterBool>  (ParameterID { "padMode", 1 }, "Blend Pad aktiv", true));

    for (int i = 0; i < IDs::numSlots; ++i)
    {
        const String n = "Slot " + String (i + 1) + " ";
        NormalisableRange<float> lvl (-48.f, 12.f, 0.1f); lvl.setSkewForCentre (-12.f);

        l.add (std::make_unique<AudioParameterBool>  (ParameterID { IDs::slot (i, "on"), 1 },    n + "On", false));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::slot (i, "level"), 1 }, n + "Level", lvl, 0.f, dB));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::slot (i, "pan"), 1 },   n + "Pan", NormalisableRange<float> (-1.f, 1.f, 0.01f), 0.f, panA));
        l.add (std::make_unique<AudioParameterBool>  (ParameterID { IDs::slot (i, "pol"), 1 },   n + "Polarity Invert", false));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::slot (i, "delay"), 1 }, n + "Phase Shift",
                                                      NormalisableRange<float> (0.f, 5.f, 0.001f, 0.5f), 0.f, ms));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::slot (i, "lc"), 1 },    n + "Low Cut",  freqRange (20.f, 500.f, 80.f), 20.f, Hz));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::slot (i, "hc"), 1 },    n + "High Cut", freqRange (2000.f, 20000.f, 7000.f), 20000.f, Hz));
        {
            // Reihenfolge der Einträge bleibt für alte Projekte gleich; 6 dB wurde hinten ergänzt
            const StringArray slopes { "12 dB/Okt", "24 dB/Okt", "36 dB/Okt", "48 dB/Okt", "6 dB/Okt" };
            l.add (std::make_unique<AudioParameterChoice> (ParameterID { IDs::slot (i, "lcs"), 1 }, n + "Low Cut Slope",  slopes, 0));
            l.add (std::make_unique<AudioParameterChoice> (ParameterID { IDs::slot (i, "hcs"), 1 }, n + "High Cut Slope", slopes, 0));
        }
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::slot (i, "low"), 1 },   n + "Low",      NormalisableRange<float> (-12.f, 12.f, 0.1f), 0.f, dB));
        // 3 Mid-Filter. MID 1 nutzt die alten IDs (midf/mid/midq) -> alte Projekte bleiben kompatibel
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::slot (i, "midf"), 1 },  n + "Mid 1 Freq", freqRange (100.f, 8000.f, 1000.f), 400.f, Hz));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::slot (i, "mid"), 1 },   n + "Mid 1",      NormalisableRange<float> (-12.f, 12.f, 0.1f), 0.f, dB));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::slot (i, "mid2f"), 1 }, n + "Mid 2 Freq", freqRange (100.f, 8000.f, 1000.f), 1000.f, Hz));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::slot (i, "mid2"), 1 },  n + "Mid 2",      NormalisableRange<float> (-12.f, 12.f, 0.1f), 0.f, dB));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::slot (i, "mid3f"), 1 }, n + "Mid 3 Freq", freqRange (100.f, 8000.f, 1000.f), 2500.f, Hz));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::slot (i, "mid3"), 1 },  n + "Mid 3",      NormalisableRange<float> (-12.f, 12.f, 0.1f), 0.f, dB));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::slot (i, "high"), 1 },  n + "High",     NormalisableRange<float> (-12.f, 12.f, 0.1f), 0.f, dB));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::slot (i, "lowf"), 1 },  n + "Low Freq",  freqRange (20.f, 20000.f, 630.f), 120.f, Hz));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::slot (i, "highf"), 1 }, n + "High Freq", freqRange (20.f, 20000.f, 630.f), 6000.f, Hz));
        {
            NormalisableRange<float> qr (0.2f, 10.0f, 0.01f); qr.setSkewForCentre (1.0f);
            auto qa = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return "Q " + String (v, 2); });
            l.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::slot (i, "midq"), 1 },  n + "Mid 1 Q", qr, 0.9f, qa));
            l.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::slot (i, "mid2q"), 1 }, n + "Mid 2 Q", qr, 0.9f, qa));
            l.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::slot (i, "mid3q"), 1 }, n + "Mid 3 Q", qr, 0.9f, qa));
            l.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::slot (i, "resq"), 1 },  n + "Resonance Q", qr, 3.0f, qa));
        }
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::slot (i, "resf"), 1 },  n + "Resonance Freq", freqRange (40.f, 300.f, 100.f), 100.f, Hz));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::slot (i, "res"), 1 },   n + "Resonance", NormalisableRange<float> (-12.f, 12.f, 0.1f), 0.f, dB));
    }
    return l;
}

//==============================================================================
IRBlendAudioProcessor::IRBlendAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  AudioChannelSet::stereo(), true)
                        .withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "IRBlendStudio", createLayout())
{
    formatManager.registerBasicFormats();

    auto p = [this] (const String& id) { return apvts.getRawParameterValue (id); };
    pIn = p ("in"); pOut = p ("out"); pMix = p ("mix"); pDyn = p ("dyn"); pLen = p ("len");
    pPadX = p ("padX"); pPadY = p ("padY"); pPadMode = p ("padMode");

    for (int i = 0; i < IDs::numSlots; ++i)
    {
        auto s = [&] (const char* n) { return p (IDs::slot (i, n)); };
        sp[(size_t) i] = { s ("on"), s ("level"), s ("pan"), s ("pol"), s ("delay"), s ("lc"), s ("hc"),
                           s ("low"), s ("midf"), s ("mid"), s ("high"), s ("resf"), s ("res"),
                           s ("lowf"), s ("highf"), s ("midq"), s ("mid2f"), s ("mid2"), s ("mid2q"),
                           s ("mid3f"), s ("mid3"), s ("mid3q"), s ("resq"), s ("lcs"), s ("hcs") };
    }

    // Alle Parameter, die das IR verändern, lösen ein Neu-Rendern aus
    for (auto* param : getParameters())
        if (auto* wp = dynamic_cast<AudioProcessorParameterWithID*> (param))
            if (wp->paramID != "in" && wp->paramID != "out" && wp->paramID != "mix" && wp->paramID != "dyn")
                apvts.addParameterListener (wp->paramID, this);

    startTimerHz (30);
}

IRBlendAudioProcessor::~IRBlendAudioProcessor()
{
    stopTimer();
}

bool IRBlendAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet(), out = layouts.getMainOutputChannelSet();
    if (out != AudioChannelSet::mono() && out != AudioChannelSet::stereo()) return false;
    if (in  != AudioChannelSet::mono() && in  != AudioChannelSet::stereo()) return false;
    return ! (in == AudioChannelSet::stereo() && out == AudioChannelSet::mono());
}

void IRBlendAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentRate = sampleRate;
    maxBlockSize = jmax (1, samplesPerBlock);
    work.setSize (2, maxBlockSize);
    dry.setSize (2, maxBlockSize);
    lastMix = pMix->load() * 0.01f;
    convolution.prepare ({ sampleRate, (uint32) samplesPerBlock, 2 });
    dynSpeaker.prepare (sampleRate);
    lastIn  = Decibels::decibelsToGain (pIn->load());
    lastOut = Decibels::decibelsToGain (pOut->load());

    dirty = true;
    if (MessageManager::existsAndIsCurrentThread())
        rebuild();
}

void IRBlendAudioProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer&)
{
    ScopedNoDenormals noDenormals;
    const int total = buffer.getNumSamples();
    if (total == 0) return;

    // Hosts (z.B. Reaper) liefern gelegentlich größere Blöcke als in prepareToPlay angekündigt.
    // Die Faltung (und ihre Überblendung) verträgt das nicht -> in passende Stücke zerlegen.
    const int chunk = jmax (1, maxBlockSize);
    for (int start = 0; start < total; start += chunk)
        processChunk (buffer, start, jmin (chunk, total - start));

    for (int ch = 2; ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, total);
}

void IRBlendAudioProcessor::processChunk (AudioBuffer<float>& buffer, int start, int n)
{
    const int numIn = getTotalNumInputChannels(), numOut = getTotalNumOutputChannels();

    work.setSize (2, n, false, false, true);   // keine Allokation: Kapazität = maxBlockSize
    dry.setSize (2, n, false, false, true);

    work.copyFrom (0, 0, buffer, 0, start, n);
    work.copyFrom (1, 0, buffer, numIn > 1 ? 1 : 0, start, n);

    const float inG = Decibels::decibelsToGain (pIn->load());
    work.applyGainRamp (0, n, lastIn, inG);
    lastIn = inG;

    for (int ch = 0; ch < 2; ++ch)
        dry.copyFrom (ch, 0, work, ch, 0, n);

    dynSpeaker.process (work, n, pDyn->load() * 0.01f);

    if (hasIR.load())
    {
        dsp::AudioBlock<float> block (work);
        convolution.process (dsp::ProcessContextReplacing<float> (block));
    }

    // Mix mit Rampe (verhindert Knacken beim Drehen)
    const float mix = pMix->load() * 0.01f;
    if (mix < 0.999f || lastMix < 0.999f)
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            auto* w = work.getWritePointer (ch);
            const auto* d = dry.getReadPointer (ch);
            for (int i = 0; i < n; ++i)
            {
                const float m = lastMix + (mix - lastMix) * (float) (i + 1) / (float) n;
                w[i] = w[i] * m + d[i] * (1.0f - m);
            }
        }
    }
    lastMix = mix;

    const float outG = Decibels::decibelsToGain (pOut->load());
    work.applyGainRamp (0, n, lastOut, outG);
    lastOut = outG;

    const float pk = jmax (work.getMagnitude (0, 0, n), work.getMagnitude (1, 0, n));
    if (pk > outPeak.load (std::memory_order_relaxed)) outPeak.store (pk, std::memory_order_relaxed);

    if (numOut == 1)
    {
        buffer.copyFrom (0, start, work.getReadPointer (0), n, 0.5f);
        buffer.addFrom  (0, start, work, 1, 0, n, 0.5f);
    }
    else
    {
        buffer.copyFrom (0, start, work, 0, 0, n);
        buffer.copyFrom (1, start, work, 1, 0, n);
    }
}

//==============================================================================
bool IRBlendAudioProcessor::readIRFile (const File& f, AudioBuffer<float>& out, double& rate)
{
    std::unique_ptr<AudioFormatReader> reader (formatManager.createReaderFor (f));
    if (reader == nullptr) return false;

    const int len = (int) std::min ((long long) reader->lengthInSamples, (long long) (reader->sampleRate * 2.0)); // max 2 s
    if (len <= 0) return false;

    AudioBuffer<float> tmp ((int) reader->numChannels, len);
    reader->read (&tmp, 0, len, 0, true, true);

    out.setSize (1, len);
    out.clear();
    for (int ch = 0; ch < tmp.getNumChannels(); ++ch)
        out.addFrom (0, 0, tmp, ch, 0, len, 1.0f / (float) tmp.getNumChannels());

    // Energie-Normalisierung -> gleiche Lautheit unabhängig vom Pegel der Datei
    double energy = 0.0;
    for (int i = 0; i < len; ++i) energy += (double) out.getSample (0, i) * out.getSample (0, i);
    if (energy > 1.0e-12)
        out.applyGain ((float) (1.0 / std::sqrt (energy)));

    rate = reader->sampleRate;
    return true;
}

bool IRBlendAudioProcessor::loadSlotFile (int slot, const File& file, bool switchOn)
{
    AudioBuffer<float> buf; double rate = 48000.0;
    if (! readIRFile (file, buf, rate)) return false;

    auto& s = slots[(size_t) slot];
    s.clear();
    s.file = file;
    s.name = file.getFileNameWithoutExtension();
    s.raw = std::move (buf);
    s.rawRate = rate;
    library->addRecent (file);
    if (switchOn)
    {
        auto* on = apvts.getParameter (IDs::slot (slot, "on"));
        on->beginChangeGesture();
        on->setValueNotifyingHost (1.0f);
        on->endChangeGesture();
    }
    dirty = true;
    return true;
}

void IRBlendAudioProcessor::clearSlot (int slot)
{
    slots[(size_t) slot].clear();
    dirty = true;
}

void IRBlendAudioProcessor::setAudition (bool shouldAudition, const File& file)
{
    if (shouldAudition && file.existsAsFile())
    {
        if (file != audition.file)
        {
            audition.clear();
            AudioBuffer<float> buf; double rate = 48000.0;
            if (readIRFile (file, buf, rate))
            {
                audition.file = file;
                audition.name = file.getFileNameWithoutExtension();
                audition.raw = std::move (buf);
                audition.rawRate = rate;
            }
        }
        auditionOn = true;
    }
    else
    {
        auditionOn = shouldAudition;
    }
    dirty = true;
}

//==============================================================================
std::array<float, IDs::numSlots> IRBlendAudioProcessor::getPadWeights() const
{
    std::array<float, IDs::numSlots> w {};
    const bool padMode = pPadMode->load() > 0.5f;
    const auto puck = IRDsp::padConstrain ({ pPadX->load(), pPadY->load() });
    float sum = 0.0f;

    for (int i = 0; i < IDs::numSlots; ++i)
    {
        const bool active = slotHasIR (i) && sp[(size_t) i].on->load() > 0.5f;
        if (! active) continue;
        if (! padMode) { w[(size_t) i] = 1.0f; continue; }
        const float d2 = puck.getDistanceSquaredFrom (IRDsp::padNode (i));
        w[(size_t) i] = 1.0f / (d2 * d2 + 1.0e-4f);
        sum += w[(size_t) i];
    }
    if (padMode && sum > 0.0f)
        for (auto& x : w) x /= sum;
    return w;
}

SlotSettings IRBlendAudioProcessor::getSlotSettings (int i, float weight) const
{
    const auto& p = sp[(size_t) i];
    SlotSettings s;
    s.gain     = Decibels::decibelsToGain (p.level->load(), -47.9f) * weight;
    s.pan      = p.pan->load();
    s.invert   = p.pol->load() > 0.5f;
    s.delayMs  = p.delay->load();
    s.lowCut   = p.lc->load();
    s.highCut  = p.hc->load();
    s.lowGain  = p.low->load();
    s.midFreq[0] = p.midf->load();  s.midGain[0] = p.mid->load();   s.midQ[0] = p.midq->load();
    s.midFreq[1] = p.mid2f->load(); s.midGain[1] = p.mid2->load();  s.midQ[1] = p.mid2q->load();
    s.midFreq[2] = p.mid3f->load(); s.midGain[2] = p.mid3->load();  s.midQ[2] = p.mid3q->load();
    s.resQ       = p.resq->load();
    s.lowCutOrder  = IRDsp::slopeIndexToOrder ((int) std::lround (p.lcs->load()));
    s.highCutOrder = IRDsp::slopeIndexToOrder ((int) std::lround (p.hcs->load()));
    s.highGain = p.high->load();
    s.resFreq  = p.resf->load();
    s.resGain  = p.res->load();
    s.lowFreq  = p.lowf->load();
    s.highFreq = p.highf->load();
    return s;
}

void IRBlendAudioProcessor::timerCallback()
{
    if (dirty.exchange (false))
        rebuild();
}

void IRBlendAudioProcessor::rebuild()
{
    dirty = false;
    const double rate = currentRate.load() > 0.0 ? currentRate.load() : 48000.0;
    const int len = jmax (64, (int) (pLen->load() * 0.001 * rate));
    renderRate = rate;

    AudioBuffer<float> stereo (2, len);
    stereo.clear();
    for (auto& b : slotRendered) { b.setSize (1, len); b.clear(); }
    bool any = false;

    if (auditionOn && audition.raw.getNumSamples() > 0)
    {
        const auto& ir = audition.at (rate);
        AudioBuffer<float> mono (1, len);
        IRDsp::renderSlot (ir.getReadPointer (0), ir.getNumSamples(), rate, SlotSettings(), mono.getWritePointer (0), len);
        stereo.copyFrom (0, 0, mono, 0, 0, len);
        stereo.copyFrom (1, 0, mono, 0, 0, len);
        any = true;
    }
    else
    {
        const auto w = getPadWeights();
        for (int i = 0; i < IDs::numSlots; ++i)
        {
            if (w[(size_t) i] <= 0.0f) continue;
            const auto s = getSlotSettings (i, w[(size_t) i]);
            const auto& ir = slots[(size_t) i].at (rate);
            auto* d = slotRendered[(size_t) i].getWritePointer (0);
            IRDsp::renderSlot (ir.getReadPointer (0), ir.getNumSamples(), rate, s, d, len);

            const float gl = jmin (1.0f, 1.0f - s.pan), gr = jmin (1.0f, 1.0f + s.pan);
            stereo.addFrom (0, 0, d, len, gl);
            stereo.addFrom (1, 0, d, len, gr);
            any = true;
        }
    }

    IRDsp::applyFadeOut (stereo, rate);

    renderedMono.setSize (1, len);
    renderedMono.copyFrom (0, 0, stereo.getReadPointer (0), len, 0.5f);
    renderedMono.addFrom  (0, 0, stereo, 1, 0, len, 0.5f);

    if (any)
    {
        convolution.loadImpulseResponse (std::move (stereo), rate,
                                         dsp::Convolution::Stereo::yes, dsp::Convolution::Trim::no,
                                         dsp::Convolution::Normalise::no);
        hasIR = true;
    }
    else
    {
        hasIR = false;
    }
    ++renderCounter;
}

//==============================================================================
AudioBuffer<float> IRBlendAudioProcessor::renderBlendMono (double rate, int len)
{
    AudioBuffer<float> mono (1, len), tmp (1, len);
    mono.clear();
    const auto w = getPadWeights();
    for (int i = 0; i < IDs::numSlots; ++i)
    {
        if (w[(size_t) i] <= 0.0f) continue;
        const auto& s = slots[(size_t) i];
        const auto ir = IRDsp::resampleMono (s.raw, s.rawRate, rate);
        IRDsp::renderSlot (ir.getReadPointer (0), ir.getNumSamples(), rate, getSlotSettings (i, w[(size_t) i]),
                           tmp.getWritePointer (0), len);
        mono.addFrom (0, 0, tmp, 0, 0, len);
    }
    IRDsp::applyFadeOut (mono, rate);
    return mono;
}

bool IRBlendAudioProcessor::exportBlend (const File& dest, const ExportPreset& preset, String& error)
{
    auto mono = renderBlendMono (preset.sampleRate, preset.length);
    const float peak = mono.getMagnitude (0, 0, mono.getNumSamples());
    if (peak <= 1.0e-9f) { error = juce::String (juce::CharPointer_UTF8 ("Kein IR geladen \xe2\x80\x93 nichts zu exportieren.")); return false; }
    mono.applyGain (0.891f / peak); // -1 dBFS

    dest.deleteFile();
    std::unique_ptr<OutputStream> os (dest.createOutputStream());
    if (os == nullptr) { error = "Datei kann nicht geschrieben werden."; return false; }

    WavAudioFormat wav;
    std::unique_ptr<AudioFormatWriter> writer (wav.createWriterFor (os.get(), preset.sampleRate, 1, 24, {}, 0));
    if (writer == nullptr) { error = "WAV-Writer konnte nicht erstellt werden."; return false; }
    os.release(); // gehört jetzt dem Writer
    writer->writeFromAudioSampleBuffer (mono, 0, mono.getNumSamples());
    return true;
}

//==============================================================================
String IRBlendAudioProcessor::autoAlign (int refSlot)
{
    const double rate = currentRate.load() > 0.0 ? currentRate.load() : 48000.0;

    std::vector<int> active;
    for (int i = 0; i < IDs::numSlots; ++i)
        if (slotHasIR (i) && sp[(size_t) i].on->load() > 0.5f)
            active.push_back (i);

    if (active.size() < 2)
        return String::fromUTF8 ("Auto Align: mindestens 2 aktive Slots n\xc3\xb6tig.");
    if (std::find (active.begin(), active.end(), refSlot) == active.end())
        refSlot = active.front();

    const int win    = (int) (0.030 * rate);   // 30 ms Analysefenster
    const int maxLag = (int) (0.005 * rate);   // Suchbereich +/- 5 ms
    const int len    = win + maxLag;

    // Bandpass 70-1200 Hz: hier entscheidet die Phasenlage, ob der Sound "voll" oder "dünn" klingt
    auto bandLimit = [rate] (float* d, int n)
    {
        Biquad hp; hp.makeHighPass (rate, 70.0, 0.7071);
        for (int k = 0; k < n; ++k) d[k] = hp.process (d[k]);
        for (int pass = 0; pass < 2; ++pass)
        {
            Biquad lp; lp.makeLowPass (rate, 1200.0, 0.7071);
            for (int k = 0; k < n; ++k) d[k] = lp.process (d[k]);
        }
    };

    // Slot so rendern, wie er klingt (inkl. EQ), aber ohne Versatz/Polarität/Pegel
    auto prepare = [&] (int i)
    {
        auto s = getSlotSettings (i, 1.0f);
        s.gain = 1.0f; s.delayMs = 0.0f; s.invert = false; s.pan = 0.0f;
        const auto& ir = slots[(size_t) i].at (rate);
        std::vector<float> v ((size_t) len);
        IRDsp::renderSlot (ir.getReadPointer (0), ir.getNumSamples(), rate, s, v.data(), len);
        bandLimit (v.data(), len);
        return v;
    };

    // Bass-/Mitten-Energie der tatsächlichen Mischung (mit Pegeln + Blend-Gewichten)
    const auto weights = getPadWeights();
    auto blendEnergy = [&] (const std::map<int, std::pair<float, bool>>& override_)
    {
        const int n = (int) (0.100 * rate);
        std::vector<float> sum ((size_t) n, 0.0f), tmp ((size_t) n);
        for (int i : active)
        {
            auto s = getSlotSettings (i, weights[(size_t) i]);
            if (auto it = override_.find (i); it != override_.end()) { s.delayMs = it->second.first; s.invert = it->second.second; }
            const auto& ir = slots[(size_t) i].at (rate);
            IRDsp::renderSlot (ir.getReadPointer (0), ir.getNumSamples(), rate, s, tmp.data(), n);
            for (int k = 0; k < n; ++k) sum[(size_t) k] += tmp[(size_t) k];
        }
        bandLimit (sum.data(), n);
        double e = 0.0;
        for (auto v : sum) e += (double) v * v;
        return e;
    };

    const auto ref = prepare (refSlot);
    const bool refInverted = sp[(size_t) refSlot].pol->load() > 0.5f;

    struct Result { int slot; double lag; bool flip; };
    std::vector<Result> results;

    for (int i : active)
    {
        if (i == refSlot) { results.push_back ({ i, 0.0, false }); continue; }
        const auto x = prepare (i);

        // Kreuzkorrelation c(lag) = sum r[n] * x[n + lag]
        std::vector<double> c ((size_t) (2 * maxLag + 1));
        for (int lag = -maxLag; lag <= maxLag; ++lag)
        {
            double sum = 0.0;
            for (int n = 0; n < win; ++n)
            {
                const int m = n + lag;
                if (m >= 0 && m < len) sum += (double) ref[(size_t) n] * x[(size_t) m];
            }
            c[(size_t) (lag + maxLag)] = sum;
        }

        int best = 0;
        for (int k = 1; k < (int) c.size(); ++k)
            if (std::abs (c[(size_t) k]) > std::abs (c[(size_t) best])) best = k;

        double frac = 0.0;
        if (best > 0 && best < (int) c.size() - 1)
        {
            const double y0 = std::abs (c[(size_t) best - 1]), y1 = std::abs (c[(size_t) best]), y2 = std::abs (c[(size_t) best + 1]);
            const double den = y0 - 2.0 * y1 + y2;
            if (std::abs (den) > 1.0e-20) frac = jlimit (-0.5, 0.5, 0.5 * (y0 - y2) / den);
        }
        results.push_back ({ i, (best - maxLag) + frac, c[(size_t) best] < 0.0 });
    }

    // Alle auf den spätesten Slot verzögern (nur positive Verzögerung möglich)
    double latest = 0.0;
    for (auto& r : results) latest = jmax (latest, r.lag);

    std::map<int, std::pair<float, bool>> proposal;
    bool clamped = false;
    for (auto& r : results)
    {
        double ms = (latest - r.lag) / rate * 1000.0;
        if (ms > 5.0) { ms = 5.0; clamped = true; }
        const bool pol = (r.slot == refSlot) ? refInverted : (r.flip != refInverted);
        proposal[r.slot] = { (float) ms, pol };
    }

    // Sicherheitsprüfung: nur übernehmen, wenn Bass/Mitten nicht schwächer werden
    const double eBefore = blendEnergy ({});
    const double eAfter  = blendEnergy (proposal);
    const double gainDb  = 10.0 * std::log10 ((eAfter + 1.0e-20) / (eBefore + 1.0e-20));

    if (gainDb < 0.05)
    {
        const auto unchanged = String::fromUTF8 (" - nichts ge\xc3\xa4ndert.");
        if (gainDb > -0.05)
            return "Auto Align: Einstellung ist bereits optimal" + unchanged;
        return String::fromUTF8 ("Auto Align: Vorschlag w\xc3\xbc""rde Bass/Mitten um ") + String (-gainDb, 1)
               + " dB schw" + String::fromUTF8 ("\xc3\xa4") + "chen" + unchanged;
    }

    auto setParam = [this] (const String& id, float value)
    {
        auto* prm = apvts.getParameter (id);
        prm->beginChangeGesture();
        prm->setValueNotifyingHost (prm->convertTo0to1 (value));
        prm->endChangeGesture();
    };

    String report = "Ausgerichtet an Slot " + String (refSlot + 1) + ":";
    for (auto& [slot, v] : proposal)
    {
        setParam (IDs::slot (slot, "delay"), v.first);
        setParam (IDs::slot (slot, "pol"), v.second ? 1.0f : 0.0f);
        report << "  S" << (slot + 1) << " " << String (v.first, 2) << " ms" << (v.second ? String::fromUTF8 (" \xc3\x98") : String());
    }
    report << "   Bass/Mitten +" << String (gainDb, 1) << " dB";
    if (clamped) report << "  (auf 5 ms begrenzt)";
    dirty = true;
    return report;
}

//==============================================================================
std::unique_ptr<XmlElement> IRBlendAudioProcessor::createStateXml()
{
    auto state = apvts.copyState();
    state.removeChild (state.getChildWithName ("SLOTS"), nullptr);
    ValueTree slotsTree ("SLOTS");
    slotsTree.setProperty ("selected", selectedSlot, nullptr);
    slotsTree.setProperty ("preset", presetName, nullptr);

    for (int i = 0; i < IDs::numSlots; ++i)
    {
        const auto& s = slots[(size_t) i];
        ValueTree t ("SLOT");
        t.setProperty ("index", i, nullptr);
        if (s.raw.getNumSamples() > 0)
        {
            t.setProperty ("file", s.file.getFullPathName(), nullptr);
            t.setProperty ("name", s.name, nullptr);
            t.setProperty ("rate", s.rawRate, nullptr);
            // IR-Daten einbetten (max. 1 s), damit Projekt/Preset auch ohne Originaldatei funktioniert
            const int n = jmin (s.raw.getNumSamples(), (int) s.rawRate);
            t.setProperty ("data", var (MemoryBlock (s.raw.getReadPointer (0), (size_t) n * sizeof (float))), nullptr);
        }
        slotsTree.appendChild (t, nullptr);
    }
    state.appendChild (slotsTree, nullptr);
    return state.createXml();
}

bool IRBlendAudioProcessor::restoreStateXml (const XmlElement& xml)
{
    auto state = ValueTree::fromXml (xml);
    if (! state.hasType (apvts.state.getType())) return false;

    auto slotsTree = state.getChildWithName ("SLOTS");
    state.removeChild (slotsTree, nullptr);
    apvts.replaceState (state);

    for (auto& s : slots) s.clear();
    presetName = {};

    if (slotsTree.isValid())
    {
        selectedSlot = jlimit (0, IDs::numSlots - 1, (int) slotsTree.getProperty ("selected", 0));
        presetName = slotsTree.getProperty ("preset").toString();
        for (auto t : slotsTree)
        {
            const int i = t.getProperty ("index", -1);
            if (! isPositiveAndBelow (i, IDs::numSlots)) continue;
            auto& s = slots[(size_t) i];

            if (auto* mb = t.getProperty ("data").getBinaryData(); mb != nullptr && mb->getSize() >= sizeof (float))
            {
                const int n = (int) (mb->getSize() / sizeof (float));
                s.raw.setSize (1, n);
                std::memcpy (s.raw.getWritePointer (0), mb->getData(), (size_t) n * sizeof (float));
                s.rawRate = (double) t.getProperty ("rate", 48000.0);
                s.file = File (t.getProperty ("file").toString());
                s.name = t.getProperty ("name").toString();
            }
            else if (const File f (t.getProperty ("file").toString()); f.existsAsFile())
            {
                loadSlotFile (i, f, false); // gespeicherten ON-Zustand nicht überschreiben
            }
        }
    }
    dirty = true;
    if (MessageManager::existsAndIsCurrentThread())
        rebuild();
    return true;
}

void IRBlendAudioProcessor::getStateInformation (MemoryBlock& destData)
{
    if (auto xml = createStateXml())
        copyXmlToBinary (*xml, destData);
}

void IRBlendAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        restoreStateXml (*xml);
}

//==============================================================================
File IRBlendAudioProcessor::getPresetFolder()
{
    auto f = File::getSpecialLocation (File::userDocumentsDirectory).getChildFile ("IRBlendStudio").getChildFile ("Presets");
    f.createDirectory();
    return f;
}

bool IRBlendAudioProcessor::savePreset (const File& file)
{
    const auto target = file.withFileExtension ("irbpreset");
    const auto oldName = presetName;
    presetName = target.getFileNameWithoutExtension();
    auto xml = createStateXml();
    if (xml == nullptr || ! xml->writeTo (target))
    {
        presetName = oldName;
        return false;
    }
    return true;
}

bool IRBlendAudioProcessor::loadPreset (const File& file)
{
    auto xml = parseXML (file);
    if (xml == nullptr || ! restoreStateXml (*xml)) return false;
    presetName = file.getFileNameWithoutExtension();
    return true;
}

void IRBlendAudioProcessor::initialiseAll()
{
    for (auto* prm : getParameters())
    {
        prm->beginChangeGesture();
        prm->setValueNotifyingHost (prm->getDefaultValue());
        prm->endChangeGesture();
    }
    for (auto& s : slots) s.clear();
    setAudition (false, {});
    presetName = {};
    selectedSlot = 0;
    dirty = true;
}

//==============================================================================
AudioProcessorEditor* IRBlendAudioProcessor::createEditor() { return new IRBlendAudioProcessorEditor (*this); }

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new IRBlendAudioProcessor(); }
