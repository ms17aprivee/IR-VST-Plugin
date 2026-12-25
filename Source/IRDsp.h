#pragma once
#include <JuceHeader.h>
#include <cmath>
#include <complex>

//==============================================================================
// Kleine, allokationsfreie Biquad-Implementierung (RBJ Audio-EQ-Cookbook).
// Wird sowohl offline (IR-Rendering) als auch im Audio-Thread (Dyn-Speaker) benutzt.
//==============================================================================
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    double z1 = 0, z2 = 0;

    void reset() noexcept { z1 = z2 = 0; }
    void setIdentity() noexcept { b0 = 1; b1 = b2 = a1 = a2 = 0; }

    inline float process (float x) noexcept
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return (float) y;
    }

    void setNormalised (double B0, double B1, double B2, double A0, double A1, double A2) noexcept
    {
        b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0;
    }

    // Betrag in dB bei Frequenz f (für die Anzeige)
    double magnitudeDb (double f, double sr) const
    {
        const double w = juce::MathConstants<double>::twoPi * f / sr;
        const std::complex<double> z1 = std::polar (1.0, -w), z2 = z1 * z1;
        const auto h = (b0 + b1 * z1 + b2 * z2) / (1.0 + a1 * z1 + a2 * z2);
        return 20.0 * std::log10 (std::abs (h) + 1.0e-12);
    }

    static double clampF (double f, double sr) { return juce::jlimit (5.0, sr * 0.49, f); }

    void makeHighPass (double sr, double f, double q)
    {
        const double w = juce::MathConstants<double>::twoPi * clampF (f, sr) / sr;
        const double c = std::cos (w), al = std::sin (w) / (2.0 * q);
        setNormalised ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void makeLowPass (double sr, double f, double q)
    {
        const double w = juce::MathConstants<double>::twoPi * clampF (f, sr) / sr;
        const double c = std::cos (w), al = std::sin (w) / (2.0 * q);
        setNormalised ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al);
    }
    // 1. Ordnung (6 dB/Okt), -3 dB bei f
    void makeHighPass1 (double sr, double f)
    {
        const double K = std::tan (juce::MathConstants<double>::pi * clampF (f, sr) / sr);
        setNormalised (1.0, -1.0, 0.0, 1.0 + K, K - 1.0, 0.0);
    }
    void makeLowPass1 (double sr, double f)
    {
        const double K = std::tan (juce::MathConstants<double>::pi * clampF (f, sr) / sr);
        setNormalised (K, K, 0.0, 1.0 + K, K - 1.0, 0.0);
    }
    void makePeak (double sr, double f, double q, double gainDb)
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w = juce::MathConstants<double>::twoPi * clampF (f, sr) / sr;
        const double c = std::cos (w), al = std::sin (w) / (2.0 * q);
        setNormalised (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
    }
    void makeLowShelf (double sr, double f, double gainDb)
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w = juce::MathConstants<double>::twoPi * clampF (f, sr) / sr;
        const double c = std::cos (w), s = std::sin (w);
        const double al = s / 2.0 * std::sqrt (2.0); // S = 1
        const double sq = 2.0 * std::sqrt (A) * al;
        setNormalised (A * ((A + 1) - (A - 1) * c + sq), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - sq),
                       (A + 1) + (A - 1) * c + sq, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - sq);
    }
    void makeHighShelf (double sr, double f, double gainDb)
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w = juce::MathConstants<double>::twoPi * clampF (f, sr) / sr;
        const double c = std::cos (w), s = std::sin (w);
        const double al = s / 2.0 * std::sqrt (2.0);
        const double sq = 2.0 * std::sqrt (A) * al;
        setNormalised (A * ((A + 1) + (A - 1) * c + sq), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - sq),
                       (A + 1) - (A - 1) * c + sq, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - sq);
    }
};

//==============================================================================
// Einstellungen eines Mixer-Slots
//==============================================================================
struct SlotSettings
{
    float gain      = 1.0f;     // linear, inkl. Blend-Gewicht
    float pan       = 0.0f;     // -1..+1
    bool  invert    = false;    // Polarität
    float delayMs   = 0.0f;     // Phasen-/Zeitversatz
    float lowCut    = 20.0f;    // Hz (<= 20 = aus)
    float highCut   = 20000.0f; // Hz (>= 20000 = aus)
    int   lowCutOrder  = 2;     // Butterworth-Ordnung: 1 = 6, 2 = 12, 4 = 24, 6 = 36, 8 = 48 dB/Okt
    int   highCutOrder = 2;
    float lowGain   = 0.0f;     // dB, Low-Shelf
    float lowFreq   = 120.0f;   // Hz, Eckfrequenz Low-Shelf
    static constexpr int numMids = 3;
    float midFreq[numMids] = { 400.0f, 1000.0f, 2500.0f }; // Hz, 3 Mid-Peaks
    float midGain[numMids] = { 0.0f, 0.0f, 0.0f };         // dB
    float midQ[numMids]    = { 0.9f, 0.9f, 0.9f };         // Güte
    float highGain  = 0.0f;     // dB, High-Shelf
    float highFreq  = 6000.0f;  // Hz, Eckfrequenz High-Shelf
    float resFreq   = 100.0f;   // Hz
    float resGain   = 0.0f;     // dB, Resonanz-Peak
    float resQ      = 3.0f;     // Güte Resonanz
};

namespace IRDsp
{
    // Mono-IR auf neue Samplerate bringen (mit Anti-Aliasing beim Heruntertakten)
    inline juce::AudioBuffer<float> resampleMono (const juce::AudioBuffer<float>& src, double srcRate, double dstRate)
    {
        if (src.getNumSamples() == 0 || std::abs (srcRate - dstRate) < 0.5)
            return src;

        const double ratio = srcRate / dstRate;
        juce::AudioBuffer<float> padded (1, src.getNumSamples() + 16);
        padded.clear();
        padded.copyFrom (0, 0, src, 0, 0, src.getNumSamples());

        if (ratio > 1.0) // Downsampling -> vorher tiefpassfiltern
        {
            for (int pass = 0; pass < 2; ++pass)
            {
                Biquad lp; lp.makeLowPass (srcRate, dstRate * 0.45, 0.7071);
                auto* d = padded.getWritePointer (0);
                for (int i = 0; i < padded.getNumSamples(); ++i) d[i] = lp.process (d[i]);
            }
        }

        const int outLen = (int) std::ceil (src.getNumSamples() / ratio);
        juce::AudioBuffer<float> out (1, juce::jmax (1, outLen));
        juce::LagrangeInterpolator interp;
        interp.reset();
        interp.process (ratio, padded.getReadPointer (0), out.getWritePointer (0), out.getNumSamples());
        return out;
    }

    // Steilheits-Auswahl: Index 0..3 = 12/24/36/48 dB (kompatibel zu v14), Index 4 = 6 dB
    inline int slopeIndexToOrder (int idx)      { static const int o[] = { 2, 4, 6, 8, 1 }; return o[juce::jlimit (0, 4, idx)]; }
    // Reihenfolge beim Durchschalten (flach -> steil)
    inline int slopeRank (int idx)              { static const int r[] = { 1, 2, 3, 4, 0 }; return r[juce::jlimit (0, 4, idx)]; }
    inline int slopeIndexFromRank (int rank)    { static const int i[] = { 4, 0, 1, 2, 3 }; return i[juce::jlimit (0, 4, rank)]; }

    inline double highShelfFreq (double f, double sr) { return juce::jmin (f, sr * 0.45); }

    // Güte der k-ten 2.-Ordnung-Sektion einer Butterworth-Kaskade (gerade Ordnung, -3 dB an der Grenzfrequenz)
    inline double butterworthQ (int order, int k)
    {
        return 1.0 / (2.0 * std::cos (juce::MathConstants<double>::pi * (2.0 * k + 1.0) / (2.0 * order)));
    }

    // Butterworth Hoch-/Tiefpass beliebiger Ordnung (1 = 6 dB/Okt, 2 = 12, 4 = 24 ...)
    inline void addButterworth (std::vector<Biquad>& v, double sr, double f, int order, bool highPass)
    {
        Biquad b;
        if (order <= 1)
        {
            if (highPass) b.makeHighPass1 (sr, f); else b.makeLowPass1 (sr, f);
            v.push_back (b);
            return;
        }
        for (int k = 0; k < order / 2; ++k)
        {
            if (highPass) b.makeHighPass (sr, f, butterworthQ (order, k));
            else          b.makeLowPass  (sr, f, butterworthQ (order, k));
            v.push_back (b);
        }
    }

    // Die aktiven EQ-Filter eines Slots (gleiche Kette für Klang UND Anzeige)
    inline std::vector<Biquad> buildEqFilters (double sr, const SlotSettings& s)
    {
        std::vector<Biquad> v;
        Biquad f;
        if (s.lowCut > 20.5f)                              addButterworth (v, sr, s.lowCut,  juce::jlimit (1, 8, s.lowCutOrder),  true);
        if (s.highCut < 19900.0f && s.highCut < sr * 0.48) addButterworth (v, sr, s.highCut, juce::jlimit (1, 8, s.highCutOrder), false);
        if (std::abs (s.lowGain)  > 0.01f)                 { f.makeLowShelf (sr, juce::jmin ((double) s.lowFreq, sr * 0.45), s.lowGain); v.push_back (f); }
        for (int m = 0; m < SlotSettings::numMids; ++m)
            if (std::abs (s.midGain[m]) > 0.01f)           { f.makePeak     (sr, s.midFreq[m], s.midQ[m], s.midGain[m]); v.push_back (f); }
        if (std::abs (s.highGain) > 0.01f)                 { f.makeHighShelf (sr, highShelfFreq (s.highFreq, sr), s.highGain); v.push_back (f); }
        if (std::abs (s.resGain)  > 0.01f)                 { f.makePeak     (sr, s.resFreq, s.resQ, s.resGain); v.push_back (f); }
        return v;
    }

    // Gesamt-Frequenzgang der EQ-Filter in dB
    inline double eqResponseDb (const std::vector<Biquad>& filters, double f, double sr)
    {
        double db = 0.0;
        for (auto& b : filters) db += b.magnitudeDb (f, sr);
        return db;
    }

    // Einen Slot rendern: Versatz, Polarität, 5-Band-EQ, Resonanz, Gain -> dest (mono, überschrieben)
    inline void renderSlot (const float* ir, int irLen, double sr, const SlotSettings& s, float* dest, int outLen)
    {
        std::fill (dest, dest + outLen, 0.0f);

        // Zeitversatz (fraktional, lineare Interpolation)
        const double d = juce::jmax (0.0, (double) s.delayMs * 0.001 * sr);
        const int di = (int) d;
        const float fr = (float) (d - di);
        for (int n = di; n < outLen; ++n)
        {
            const int m = n - di;
            const float a = (m < irLen) ? ir[m] : 0.0f;
            const float b = (m - 1 >= 0 && m - 1 < irLen) ? ir[m - 1] : 0.0f;
            dest[n] = (1.0f - fr) * a + fr * b;
        }

        auto run = [dest, outLen] (Biquad& f)
        {
            f.reset();
            for (int n = 0; n < outLen; ++n) dest[n] = f.process (dest[n]);
        };

        for (auto& f : buildEqFilters (sr, s))
            run (f);

        const float g = s.gain * (s.invert ? -1.0f : 1.0f);
        juce::FloatVectorOperations::multiply (dest, g, outLen);
    }

    inline void applyFadeOut (juce::AudioBuffer<float>& buf, double sr)
    {
        const int len = buf.getNumSamples();
        const int fade = juce::jmin (len / 4, (int) (0.010 * sr));
        if (fade <= 1) return;
        for (int ch = 0; ch < buf.getNumChannels(); ++ch)
        {
            auto* d = buf.getWritePointer (ch);
            for (int i = 0; i < fade; ++i)
            {
                const float t = (float) i / (float) fade;
                d[len - fade + i] *= 0.5f * (1.0f + std::cos (t * juce::MathConstants<float>::pi));
            }
        }
    }

    // Blend-Pad: Knotenpositionen (normiert 0..1) auf einem Fünfeck
    inline juce::Point<float> padNode (int i)
    {
        const float a = -juce::MathConstants<float>::halfPi + (float) i * juce::MathConstants<float>::twoPi / 5.0f;
        return { 0.5f + 0.38f * std::cos (a), 0.5f + 0.38f * std::sin (a) };
    }

    // Blend-Punkt auf das Fünfeck begrenzen (außerhalb -> nächster Punkt auf dem Rand)
    inline juce::Point<float> padConstrain (juce::Point<float> p)
    {
        juce::Path penta;
        for (int i = 0; i < 5; ++i)
        {
            if (i == 0) penta.startNewSubPath (padNode (i)); else penta.lineTo (padNode (i));
        }
        penta.closeSubPath();
        if (penta.contains (p)) return p;

        juce::Point<float> best = p;
        float bestD = std::numeric_limits<float>::max();
        for (int i = 0; i < 5; ++i)
        {
            const juce::Line<float> edge (padNode (i), padNode ((i + 1) % 5));
            const auto q = edge.findNearestPointTo (p);
            const float d = q.getDistanceSquaredFrom (p);
            if (d < bestD) { bestD = d; best = q; }
        }
        return best;
    }
}

//==============================================================================
// "Dynamic Speaker": vereinfachte, pegelabhängige Lautsprecher-Emulation.
// Hüllkurve steuert Resonanz-Kompression im Bass, HF-Verdichtung (Cone-Breakup)
// und eine weiche Auslenkungs-Sättigung. Läuft VOR der Faltung.
// (Annäherung – keine Nachbildung der proprietären ML-basierten IRDX-Technologie.)
//==============================================================================
class DynamicSpeaker
{
public:
    // Pegelabhängige Filter (auch für die Anzeige des Frequenzgangs benutzt)
    static void makeFilters (double sr, float amount, float exc, Biquad& res, Biquad& hf)
    {
        res.makePeak (sr, 100.0 * (1.0 - 0.18 * exc), 1.6, amount * (3.0 - 9.0 * exc)); // leise: Bump, laut: Bass-Kompression
        hf.makeHighShelf (sr, juce::jmin (3500.0, sr * 0.4), -amount * 6.0 * exc);      // laut: Breakup/Verdichtung oben
    }

    // Kombinierter Filter-Frequenzgang in dB
    static double responseDb (double f, double sr, float amount, float exc)
    {
        Biquad r, h;
        makeFilters (sr, amount, exc, r, h);
        return r.magnitudeDb (f, sr) + h.magnitudeDb (f, sr);
    }

    float getExcursion() const noexcept { return excDisplay.load (std::memory_order_relaxed); }

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        attack  = (float) std::exp (-1.0 / (0.002 * sr));
        release = (float) std::exp (-1.0 / (0.120 * sr));
        reset();
    }

    void reset()
    {
        env = 0.0f;
        for (auto& f : res) f.reset();
        for (auto& f : hf)  f.reset();
    }

    void process (juce::AudioBuffer<float>& buf, int numSamples, float amount) noexcept
    {
        if (amount <= 0.001f) { excDisplay.store (0.0f, std::memory_order_relaxed); return; }
        constexpr int chunk = 32;
        const int nch = juce::jmin (2, buf.getNumChannels());
        const float drive = 1.0f + amount * 3.0f;

        for (int start = 0; start < numSamples; start += chunk)
        {
            const int len = juce::jmin (chunk, numSamples - start);

            // Hüllkurve (Peak-Follower über beide Kanäle)
            for (int i = 0; i < len; ++i)
            {
                float x = 0.0f;
                for (int ch = 0; ch < nch; ++ch) x = juce::jmax (x, std::abs (buf.getSample (ch, start + i)));
                const float c = x > env ? attack : release;
                env = c * env + (1.0f - c) * x;
            }

            const float exc = juce::jlimit (0.0f, 1.0f, env * drive);              // "Auslenkung"
            excDisplay.store (exc, std::memory_order_relaxed);
            for (int ch = 0; ch < nch; ++ch)
                makeFilters (sr, amount, exc, res[ch], hf[ch]);

            const float d = 1.0f + amount * 2.0f;
            for (int ch = 0; ch < nch; ++ch)
            {
                auto* p = buf.getWritePointer (ch, start);
                for (int i = 0; i < len; ++i)
                {
                    float y = hf[ch].process (res[ch].process (p[i]));
                    const float sat = std::tanh (d * y) / d;
                    p[i] = y + amount * (sat - y);
                }
            }
        }
    }

private:
    double sr = 48000.0;
    float attack = 0.0f, release = 0.0f, env = 0.0f;
    std::atomic<float> excDisplay { 0.0f };
    Biquad res[2], hf[2];
};
