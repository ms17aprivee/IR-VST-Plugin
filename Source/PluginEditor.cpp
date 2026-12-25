#include "PluginEditor.h"

using namespace juce;
namespace C = Colours_;

static Font uiFont (float h, bool bold = false)
{
    return Font (FontOptions (h, bold ? Font::bold : Font::plain));
}

static void drawPanel (Graphics& g, Rectangle<int> r, const String& title)
{
    auto rf = r.toFloat().reduced (4.0f);
    g.setColour (C::panel);
    g.fillRoundedRectangle (rf, 6.0f);
    g.setColour (C::outline);
    g.drawRoundedRectangle (rf, 6.0f, 1.0f);
    if (title.isNotEmpty())
    {
        g.setColour (C::textDim);
        g.setFont (uiFont (11.0f, true));
        g.drawText (title, rf.reduced (12.0f, 6.0f).removeFromTop (16.0f), Justification::centredLeft);
    }
}

//==============================================================================
IRLookAndFeel::IRLookAndFeel()
{
    setColour (ResizableWindow::backgroundColourId, C::bg);
    setColour (Slider::textBoxTextColourId, C::text);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    setColour (Slider::rotarySliderFillColourId, C::accent);
    setColour (Label::textColourId, C::text);
    setColour (TextButton::buttonColourId, C::panelHi);
    setColour (TextButton::buttonOnColourId, C::accent);
    setColour (TextButton::textColourOffId, C::text);
    setColour (TextButton::textColourOnId, Colour (0xff1a1a1a));
    setColour (ToggleButton::textColourId, C::text);
    setColour (ToggleButton::tickColourId, C::accent);
    setColour (TextEditor::backgroundColourId, C::bg);
    setColour (TextEditor::outlineColourId, C::outline);
    setColour (TextEditor::focusedOutlineColourId, C::accent);
    setColour (TextEditor::textColourId, C::text);
    setColour (ListBox::backgroundColourId, C::bg);
    setColour (ListBox::outlineColourId, C::outline);
    setColour (ScrollBar::thumbColourId, C::outline);
    setColour (PopupMenu::backgroundColourId, C::panel);
    setColour (PopupMenu::textColourId, C::text);
    setColour (PopupMenu::highlightedBackgroundColourId, C::accent);
    setColour (PopupMenu::highlightedTextColourId, Colours::black);
    setColour (CaretComponent::caretColourId, C::accent);
}

void IRLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float start, float end, Slider& s)
{
    const auto bounds = Rectangle<int> (x, y, w, h).toFloat().reduced (4.0f);
    const float radius = jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float angle = start + pos * (end - start);
    const auto fill = s.findColour (Slider::rotarySliderFillColourId);

    // Körper
    g.setColour (C::bg);
    g.fillEllipse (Rectangle<float> (radius * 1.5f, radius * 1.5f).withCentre (centre));
    g.setColour (C::panelHi);
    g.drawEllipse (Rectangle<float> (radius * 1.5f, radius * 1.5f).withCentre (centre), 1.5f);

    // Bahn
    Path track;
    track.addCentredArc (centre.x, centre.y, radius - 2.0f, radius - 2.0f, 0.0f, start, end, true);
    g.setColour (C::outline);
    g.strokePath (track, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));

    // Wert (bipolar ab Mitte, falls Bereich symmetrisch)
    const bool bipolar = s.getMinimum() < 0.0 && std::abs (s.getMinimum() + s.getMaximum()) < 1.0e-6;
    const float from = bipolar ? (start + end) * 0.5f : start;
    Path val;
    val.addCentredArc (centre.x, centre.y, radius - 2.0f, radius - 2.0f, 0.0f, jmin (from, angle), jmax (from, angle), true);
    g.setColour (fill);
    g.strokePath (val, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));

    // Zeiger
    const float r1 = radius * 0.25f, r2 = radius * 0.68f;
    g.setColour (C::text);
    g.drawLine (centre.x + r1 * std::sin (angle), centre.y - r1 * std::cos (angle),
                centre.x + r2 * std::sin (angle), centre.y - r2 * std::cos (angle), 2.2f);
}

void IRLookAndFeel::drawLinearSlider (Graphics& g, int x, int y, int w, int h, float pos, float, float,
                                      Slider::SliderStyle, Slider& s)
{
    const auto r = Rectangle<int> (x, y, w, h).toFloat();
    const auto track = r.withSizeKeepingCentre (r.getWidth(), 6.0f);
    g.setColour (C::bg);
    g.fillRoundedRectangle (track, 3.0f);
    g.setColour (s.findColour (Slider::rotarySliderFillColourId));
    g.fillRoundedRectangle (track.withRight (pos), 3.0f);
    g.setColour (C::text);
    g.fillRoundedRectangle (Rectangle<float> (6.0f, 16.0f).withCentre ({ pos, r.getCentreY() }), 2.0f);
}

void IRLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    auto c = b.getToggleState() ? b.findColour (TextButton::buttonOnColourId) : b.findColour (TextButton::buttonColourId);
    if (over) c = c.brighter (0.12f);
    if (down) c = c.darker (0.15f);
    if (! b.isEnabled()) c = b.findColour (TextButton::buttonColourId).withMultipliedAlpha (0.35f);
    g.setColour (c);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (C::outline);
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
}

void IRLookAndFeel::drawToggleButton (Graphics& g, ToggleButton& b, bool over, bool)
{
    auto r = b.getLocalBounds().toFloat();
    auto box = r.removeFromLeft (r.getHeight()).reduced (4.0f);
    g.setColour (over ? C::panelHi.brighter (0.1f) : C::panelHi);
    g.fillRoundedRectangle (box, 3.0f);
    if (b.getToggleState())
    {
        g.setColour (C::accent);
        g.fillRoundedRectangle (box.reduced (3.0f), 2.0f);
    }
    g.setColour (C::text);
    g.setFont (uiFont (12.0f));
    g.drawText (b.getButtonText(), r.withTrimmedLeft (4.0f), Justification::centredLeft);
}

Font IRLookAndFeel::getTextButtonFont (TextButton&, int h)
{
    return uiFont (jmin (13.0f, (float) h * 0.55f), true);
}

//==============================================================================
Knob::Knob (const String& name, Colour c)
{
    slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (Slider::TextBoxBelow, false, 68, 16);
    slider.setColour (Slider::rotarySliderFillColourId, c);
    slider.setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    slider.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    label.setText (name, dontSendNotification);
    label.setJustificationType (Justification::centred);
    label.setFont (uiFont (10.5f, true));
    label.setColour (Label::textColourId, C::textDim);
    addAndMakeVisible (slider);
    addAndMakeVisible (label);
}

void Knob::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (14));
    slider.setBounds (r);
}

void Knob::attach (AudioProcessorValueTreeState& s, const String& id)
{
    att.reset();
    att = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (s, id, slider);
}

//==============================================================================
std::vector<float> ResponseView::analyse (const AudioBuffer<float>& ir, double rate)
{
    constexpr int order = 14, size = 1 << order;
    std::vector<float> data ((size_t) size * 2, 0.0f);
    const int n = jmin (size, ir.getNumSamples());
    if (n == 0) return {};
    std::copy (ir.getReadPointer (0), ir.getReadPointer (0) + n, data.begin());

    dsp::FFT fft (order);
    fft.performFrequencyOnlyForwardTransform (data.data());

    std::vector<float> out ((size_t) numPoints);
    const double binHz = rate / size;
    for (int p = 0; p < numPoints; ++p)
    {
        const double f = 20.0 * std::pow (1000.0, (double) p / (numPoints - 1)); // 20 Hz..20 kHz
        int b0 = (int) (f * std::pow (2.0, -1.0 / 12.0) / binHz);
        int b1 = (int) (f * std::pow (2.0,  1.0 / 12.0) / binHz);
        b0 = jlimit (1, size / 2 - 1, b0);
        b1 = jlimit (b0, size / 2 - 1, b1);
        double pw = 0.0;
        for (int b = b0; b <= b1; ++b) pw += (double) data[(size_t) b] * data[(size_t) b];
        pw /= (b1 - b0 + 1);
        out[(size_t) p] = (float) (10.0 * std::log10 (pw + 1.0e-12));
    }
    return out;
}

void ResponseView::setCurves (const AudioBuffer<float>* combined, const AudioBuffer<float>* slot, Colour c, double rate)
{
    combinedDb = combined != nullptr ? analyse (*combined, rate) : std::vector<float>();
    slotDb     = slot != nullptr     ? analyse (*slot, rate)     : std::vector<float>();
    slotColour = c;
    repaint();
}

void ResponseView::setPreview (const AudioBuffer<float>* ir, double rate)
{
    previewDb = ir != nullptr ? analyse (*ir, rate) : std::vector<float>();
    repaint();
}

void ResponseView::setDyn (float amount, float excursion, double rate)
{
    if (std::abs (amount - dynAmount) < 1.0e-4f && std::abs (excursion - dynExc) < 0.005f) return;
    dynAmount = amount;
    dynExc = excursion;
    dynRate = rate;
    repaint();
}

void ResponseView::setEq (const SlotSettings& s, Colour c, double rate, bool slotLoaded)
{
    auto same = [] (const SlotSettings& x, const SlotSettings& y)
    {
        for (int m = 0; m < SlotSettings::numMids; ++m)
            if (x.midFreq[m] != y.midFreq[m] || x.midGain[m] != y.midGain[m] || x.midQ[m] != y.midQ[m]) return false;
        return x.lowCut == y.lowCut && x.highCut == y.highCut && x.lowGain == y.lowGain && x.highGain == y.highGain
            && x.resFreq == y.resFreq && x.resGain == y.resGain && x.resQ == y.resQ
            && x.lowFreq == y.lowFreq && x.highFreq == y.highFreq
            && x.lowCutOrder == y.lowCutOrder && x.highCutOrder == y.highCutOrder;
    };
    if (eqValid && same (s, eqSettings) && c == eqColour && slotLoaded == eqLoaded) return;
    eqSettings = s;
    eqColour = c;
    eqRate = rate;
    eqLoaded = slotLoaded;
    eqValid = true;
    repaint();
}

// EQ-Gesamtkurve des ausgewählten Slots + Punkte für jeden Filter (eigene Skala +/-18 dB, 0 dB = Mitte)
void ResponseView::paintEq (Graphics& g, Rectangle<float> a)
{
    if (! eqValid) return;
    constexpr float range = 18.0f;
    const float mid = a.getCentreY();
    auto yOf = [&] (double db) { return jmap ((float) jlimit (-range, range, (float) db), range, -range, a.getY(), a.getBottom()); };
    auto xOf = [&] (double f)  { return a.getX() + a.getWidth() * (float) (std::log10 (jlimit (20.0, 20000.0, f) / 20.0) / 3.0); };

    const auto filters = IRDsp::buildEqFilters (eqRate, eqSettings);
    const auto col = eqColour.withAlpha (eqLoaded ? 1.0f : 0.4f);

    // 0-dB-Linie der EQ-Skala + rechte Beschriftung
    g.setColour (col.withAlpha (0.25f));
    g.drawHorizontalLine ((int) mid, a.getX(), a.getRight());
    g.setFont (uiFont (9.0f, true));
    g.setColour (col.withAlpha (0.8f));
    for (int d : { 12, 0, -12 })
        g.drawText ((d > 0 ? "+" : "") + String (d), (int) a.getRight() + 2, (int) yOf (d) - 6, 24, 12, Justification::centredLeft);
    g.drawText ("EQ", (int) a.getRight() + 2, (int) a.getY() - 2, 24, 12, Justification::centredLeft);

    // Bedienhinweis
    {
        const String hint ("Ziehen oder Shift + Maus: Punkt verschieben   Shift + Rad: Q (M1-M3, RES) / Steilheit (LC, HC)   Doppelklick: Reset");
        g.setFont (uiFont (9.5f));
        const float w = (float) GlyphArrangement::getStringWidthInt (uiFont (9.5f), hint) + 10.0f;
        auto hr = a.reduced (4.0f, 3.0f).removeFromBottom (14.0f).withWidth (w);
        g.setColour (C::bg.withAlpha (0.8f));
        g.fillRoundedRectangle (hr, 3.0f);
        g.setColour (C::textDim);
        g.drawText (hint, hr, Justification::centred);
    }

    // Kurve
    Path p;
    for (int i = 0; i < numPoints; ++i)
    {
        const double f = 20.0 * std::pow (1000.0, (double) i / (numPoints - 1));
        const float x = xOf (f), y = yOf (IRDsp::eqResponseDb (filters, f, eqRate));
        if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
    }
    Path fill (p);
    fill.lineTo (a.getRight(), mid);
    fill.lineTo (a.getX(), mid);
    fill.closeSubPath();
    g.setColour (col.withAlpha (0.10f));
    g.fillPath (fill);
    g.setColour (col);
    g.strokePath (p, PathStrokeType (1.8f));

    // Punkte an den eingestellten Frequenzen
    struct Node { const char* name; double freq; bool active; const char* freqId; const char* gainId; const char* qId; const char* slopeId; };
    const auto& s = eqSettings;
    const Node nodes[] =
    {
        { "LC",   s.lowCut,                                    s.lowCut > 20.5f,                 "lc",    nullptr, nullptr, "lcs" },
        { "LOW",  jmin ((double) s.lowFreq, eqRate * 0.45),    std::abs (s.lowGain) > 0.01f,     "lowf",  "low",   nullptr, nullptr },
        { "RES",  s.resFreq,                                   std::abs (s.resGain) > 0.01f,     "resf",  "res",   "resq",  nullptr },
        { "M1",   s.midFreq[0],                                std::abs (s.midGain[0]) > 0.01f,  "midf",  "mid",   "midq",  nullptr },
        { "M2",   s.midFreq[1],                                std::abs (s.midGain[1]) > 0.01f,  "mid2f", "mid2",  "mid2q", nullptr },
        { "M3",   s.midFreq[2],                                std::abs (s.midGain[2]) > 0.01f,  "mid3f", "mid3",  "mid3q", nullptr },
        { "HIGH", IRDsp::highShelfFreq (s.highFreq, eqRate),   std::abs (s.highGain) > 0.01f,    "highf", "high",  nullptr, nullptr },
        { "HC",   s.highCut,                                   s.highCut < 19900.0f,             "hc",    nullptr, nullptr, "hcs" },
    };
    hitNodes.clear();
    // Erst alle Punkte zeichnen, dann Beschriftungen kollisionsfrei platzieren
    std::vector<Rectangle<float>> placed;
    struct Lbl { const Node* n; float x, y; };
    std::vector<Lbl> lbls;
    for (const auto& n : nodes)
    {
        const float x = xOf (n.freq);
        const float y = yOf (IRDsp::eqResponseDb (filters, n.freq, eqRate));
        const float r = n.active ? 5.0f : 3.5f;
        g.setColour (C::bg);
        g.fillEllipse (Rectangle<float> (r * 2 + 3, r * 2 + 3).withCentre ({ x, y }));
        g.setColour (n.active ? col : C::textDim.withAlpha (0.7f));
        if (n.active) g.fillEllipse (Rectangle<float> (r * 2, r * 2).withCentre ({ x, y }));
        else          g.drawEllipse (Rectangle<float> (r * 2, r * 2).withCentre ({ x, y }), 1.2f);
        placed.push_back (Rectangle<float> (r * 2 + 2, r * 2 + 2).withCentre ({ x, y }));
        lbls.push_back ({ &n, x, y });

        const int idx = (int) hitNodes.size();
        hitNodes.push_back ({ { x, y }, n.name, n.freqId, n.gainId, n.qId, n.slopeId });
        if (idx == hovered || idx == dragging)
        {
            g.setColour (Colours::white.withAlpha (0.9f));
            g.drawEllipse (Rectangle<float> (18.0f, 18.0f).withCentre ({ x, y }), 1.5f);
        }
    }

    g.setFont (uiFont (9.5f, true));
    for (const auto& l : lbls)
    {
        const float w = (float) GlyphArrangement::getStringWidthInt (uiFont (9.5f, true), l.n->name) + 8.0f;
        const float offsets[] = { -16.0f, 16.0f, -29.0f, 29.0f, -42.0f, 42.0f };
        Rectangle<float> best;
        for (float off : offsets)
        {
            auto rc = Rectangle<float> (w, 12.0f).withCentre ({ l.x, l.y + off })
                          .constrainedWithin (a.reduced (1.0f));
            bool hit = false;
            for (auto& q : placed) if (q.intersects (rc)) { hit = true; break; }
            best = rc;
            if (! hit) break;
        }
        placed.push_back (best);
        g.setColour (C::bg.withAlpha (0.85f));
        g.fillRoundedRectangle (best, 3.0f);
        g.setColour (l.n->active ? col : C::textDim.withAlpha (0.8f));
        g.drawText (l.n->name, best, Justification::centred);
    }

    // Wert-Anzeige für den aktiven Punkt
    const int act = dragging >= 0 ? dragging : hovered;
    if (proc != nullptr && isPositiveAndBelow (act, (int) hitNodes.size()))
    {
        const auto& hn = hitNodes[(size_t) act];
        String txt = hn.name;
        if (hn.freqId != nullptr) txt << "  " << param (hn.freqId)->getCurrentValueAsText();
        if (hn.gainId != nullptr) txt << "  " << param (hn.gainId)->getCurrentValueAsText();
        if (hn.qId != nullptr) txt << "  " << param (hn.qId)->getCurrentValueAsText();
        if (hn.slopeId != nullptr) txt << "  " << param (hn.slopeId)->getCurrentValueAsText();
        if (hn.freqId != nullptr && String (hn.freqId) == "lc" && eqSettings.lowCut <= 20.5f)
            txt = "LC  Off (nach rechts ziehen)  " + param ("lcs")->getCurrentValueAsText();
        if (hn.freqId != nullptr && String (hn.freqId) == "hc" && eqSettings.highCut >= 19900.0f)
            txt = "HC  Off (nach links ziehen)  " + param ("hcs")->getCurrentValueAsText();
        g.setFont (uiFont (11.0f, true));
        const float w = (float) GlyphArrangement::getStringWidthInt (uiFont (11.0f, true), txt) + 14.0f;
        auto box = Rectangle<float> (w, 20.0f).withCentre (hn.pos.translated (0.0f, hn.pos.y > a.getCentreY() ? -34.0f : 34.0f))
                       .constrainedWithin (a.reduced (2.0f));
        g.setColour (C::panelHi.withAlpha (0.95f));
        g.fillRoundedRectangle (box, 4.0f);
        g.setColour (col);
        g.drawRoundedRectangle (box, 4.0f, 1.0f);
        g.setColour (C::text);
        g.drawText (txt, box, Justification::centred);
    }
}

RangedAudioParameter* ResponseView::param (const char* id) const
{
    return proc->apvts.getParameter (IDs::slot (slot, id));
}

int ResponseView::findNode (Point<float> p) const
{
    int best = -1; float bestD = 12.0f * 12.0f;
    for (int i = 0; i < (int) hitNodes.size(); ++i)
    {
        const float d = hitNodes[(size_t) i].pos.getDistanceSquaredFrom (p);
        if (d < bestD) { bestD = d; best = i; }
    }
    return best;
}

void ResponseView::refreshEqFromProcessor()
{
    if (proc == nullptr) return;
    eqSettings = proc->getSlotEq (slot);
    repaint();
}

// Bedienung: Maus über einen Punkt, Shift halten und Maus bewegen -> Frequenz/Verstärkung.
// Shift loslassen beendet das Verschieben. Shift + Mausrad auf MID -> Güte Q.
void ResponseView::grab (int index, Point<float> pos)
{
    if (proc == nullptr || ! isPositiveAndBelow (index, (int) hitNodes.size())) return;
    dragging = index;
    startMouse = pos;
    const auto& hn = hitNodes[(size_t) index];
    if (hn.freqId != nullptr) { auto* p = param (hn.freqId); startFreq = p->convertFrom0to1 (p->getValue()); p->beginChangeGesture(); }
    if (hn.gainId != nullptr) { auto* p = param (hn.gainId); startGain = p->convertFrom0to1 (p->getValue()); p->beginChangeGesture(); }
    setMouseCursor (MouseCursor::DraggingHandCursor);
    repaint();
}

void ResponseView::release()
{
    if (proc == nullptr || dragging < 0) return;
    const auto& hn = hitNodes[(size_t) dragging];
    if (hn.freqId != nullptr) param (hn.freqId)->endChangeGesture();
    if (hn.gainId != nullptr) param (hn.gainId)->endChangeGesture();
    dragging = -1;
    repaint();
}

void ResponseView::applyMove (Point<float> pos)
{
    const auto& hn = hitNodes[(size_t) dragging];
    const auto d = pos - startMouse;
    if (hn.freqId != nullptr)
    {
        // Breite der Anzeige = 3 Dekaden (20 Hz .. 20 kHz)
        const float f = startFreq * std::pow (10.0f, 3.0f * d.x / jmax (1.0f, plotArea.getWidth()));
        auto* p = param (hn.freqId);
        p->setValueNotifyingHost (p->convertTo0to1 (p->getNormalisableRange().snapToLegalValue (f)));
    }
    if (hn.gainId != nullptr)
    {
        // Höhe der Anzeige = 36 dB (EQ-Skala +/-18 dB)
        const float g = startGain - d.y * 36.0f / jmax (1.0f, plotArea.getHeight());
        auto* p = param (hn.gainId);
        p->setValueNotifyingHost (p->convertTo0to1 (p->getNormalisableRange().snapToLegalValue (g)));
    }
    refreshEqFromProcessor();
}

void ResponseView::mouseMove (const MouseEvent& e)
{
    if (dragging >= 0)
    {
        if (e.mods.isShiftDown()) { applyMove (e.position); return; }
        release();
    }

    const int h = proc != nullptr ? findNode (e.position) : -1;
    if (h != hovered)
    {
        hovered = h;
        setMouseCursor (h >= 0 ? MouseCursor::PointingHandCursor : MouseCursor::NormalCursor);
        repaint();
    }
    if (hovered >= 0 && e.mods.isShiftDown())
        grab (hovered, e.position);
}

void ResponseView::modifierKeysChanged (const ModifierKeys& mods)
{
    if (! mods.isShiftDown() && dragging >= 0)
        release();
    else if (mods.isShiftDown() && dragging < 0 && hovered >= 0)
        grab (hovered, getMouseXYRelative().toFloat());
}

void ResponseView::mouseDown (const MouseEvent& e)
{
    if (proc == nullptr || ! e.mods.isLeftButtonDown()) return;
    const int n = dragging >= 0 ? dragging : findNode (e.position);
    if (n < 0) return;
    release();
    grab (n, e.position);
}

void ResponseView::mouseDrag (const MouseEvent& e)
{
    if (dragging >= 0) applyMove (e.position);
}

void ResponseView::mouseUp (const MouseEvent& e)
{
    release();
    if (e.mods.isShiftDown() && hovered >= 0)  // Shift gehalten -> im Shift-Modus weitermachen
        grab (hovered, e.position);
}

void ResponseView::mouseExit (const MouseEvent&)
{
    release();
    if (hovered >= 0) { hovered = -1; setMouseCursor (MouseCursor::NormalCursor); repaint(); }
}

void ResponseView::mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& w)
{
    const int n = dragging >= 0 ? dragging : findNode (e.position);
    if (proc == nullptr || ! e.mods.isShiftDown() || n < 0
        || (hitNodes[(size_t) n].qId == nullptr && hitNodes[(size_t) n].slopeId == nullptr))
    {
        Component::mouseWheelMove (e, w);
        return;
    }
    // Windows wandelt Shift + Rad oft in horizontales Scrollen um -> beide Achsen berücksichtigen
    float delta = std::abs (w.deltaY) > std::abs (w.deltaX) ? w.deltaY : w.deltaX;
    if (w.isReversed) delta = -delta;
    const auto& hn = hitNodes[(size_t) n];

    if (hn.qId != nullptr)
    {
        auto* q = param (hn.qId);
        const float cur = q->convertFrom0to1 (q->getValue());
        const float next = q->getNormalisableRange().snapToLegalValue (cur * std::pow (2.0f, delta * 2.0f));
        q->beginChangeGesture();
        q->setValueNotifyingHost (q->convertTo0to1 (next));
        q->endChangeGesture();
    }
    else
    {
        // Steilheit in Stufen: eine Rasterung = eine Stufe (Touchpads werden aufsummiert)
        wheelAccum += delta;
        if (std::abs (wheelAccum) < 0.1f) return;
        const int step = wheelAccum > 0 ? 1 : -1;
        wheelAccum = 0.0f;
        auto* sp = dynamic_cast<AudioParameterChoice*> (param (hn.slopeId));
        if (sp == nullptr) return;
        const int idx = IRDsp::slopeIndexFromRank (jlimit (0, 4, IRDsp::slopeRank (sp->getIndex()) + step));
        sp->beginChangeGesture();
        *sp = idx;
        sp->endChangeGesture();
    }
    refreshEqFromProcessor();
}

void ResponseView::mouseDoubleClick (const MouseEvent& e)
{
    if (proc == nullptr) return;
    const int n = findNode (e.position);
    if (n < 0) return;
    const auto& hn = hitNodes[(size_t) n];
    for (const char* id : { hn.freqId, hn.gainId, hn.qId, hn.slopeId })
    {
        if (id == nullptr) continue;
        auto* p = param (id);
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->getDefaultValue());
        p->endChangeGesture();
    }
    refreshEqFromProcessor();
}

Path ResponseView::makePath (const std::vector<float>& db, Rectangle<float> a, float ref) const
{
    Path p;
    for (int i = 0; i < (int) db.size(); ++i)
    {
        const float x = a.getX() + a.getWidth() * (float) i / (float) (db.size() - 1);
        const float v = jlimit (-42.0f, 6.0f, db[(size_t) i] - ref);
        const float y = jmap (v, 6.0f, -42.0f, a.getY(), a.getBottom());
        if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
    }
    return p;
}

void ResponseView::paint (Graphics& g)
{
    auto a = getLocalBounds().toFloat().reduced (8.0f, 4.0f).withTrimmedLeft (24.0f).withTrimmedRight (22.0f).withTrimmedBottom (14.0f);
    plotArea = a;
    g.setColour (C::bg);
    g.fillRoundedRectangle (a.expanded (2.0f), 4.0f);

    g.setFont (uiFont (9.5f));
    const float freqs[] = { 50, 100, 200, 500, 1000, 2000, 5000, 10000 };
    for (float f : freqs)
    {
        const float x = a.getX() + a.getWidth() * (float) (std::log10 (f / 20.0) / 3.0);
        g.setColour (C::outline.withAlpha (0.6f));
        g.drawVerticalLine ((int) x, a.getY(), a.getBottom());
        g.setColour (C::textDim);
        g.drawText (f >= 1000 ? String (f / 1000, 0) + "k" : String ((int) f), (int) x - 15, (int) a.getBottom() + 1, 30, 12, Justification::centred);
    }
    for (int d = 0; d >= -42; d -= 6)
    {
        const float y = jmap ((float) d, 6.0f, -42.0f, a.getY(), a.getBottom());
        g.setColour (C::outline.withAlpha (d == 0 ? 1.0f : 0.5f));
        g.drawHorizontalLine ((int) y, a.getX(), a.getRight());
        g.setColour (C::textDim);
        g.drawText (String (d), (int) a.getX() - 26, (int) y - 6, 22, 12, Justification::centredRight);
    }

    auto refOf = [] (const std::vector<float>& v) { return v.empty() ? 0.0f : *std::max_element (v.begin(), v.end()); };

    if (! previewDb.empty())
    {
        auto p = makePath (previewDb, a, refOf (previewDb));
        Path dashed;
        const float dashes[] = { 4.0f, 4.0f };
        PathStrokeType (1.5f).createDashedStroke (dashed, p, dashes, 2);
        g.setColour (C::text.withAlpha (0.55f));
        g.fillPath (dashed);
    }
    if (! combinedDb.empty())
    {
        auto p = makePath (combinedDb, a, refOf (combinedDb));
        Path fill (p);
        fill.lineTo (a.getRight(), a.getBottom());
        fill.lineTo (a.getX(), a.getBottom());
        fill.closeSubPath();
        g.setGradientFill (ColourGradient (C::accent.withAlpha (0.35f), 0, a.getY(), C::accent.withAlpha (0.02f), 0, a.getBottom(), false));
        g.fillPath (fill);
        g.setColour (C::accent);
        g.strokePath (p, PathStrokeType (2.0f));
    }
    // Dynamic Speaker: Bereich zwischen leise und laut gespielt + Live-Kurve
    if (! combinedDb.empty() && dynAmount > 0.001f)
    {
        const auto dynCol = Colour (0xff3bc6c0);
        auto withDyn = [&] (float exc)
        {
            std::vector<float> v (combinedDb);
            for (int i = 0; i < (int) v.size(); ++i)
            {
                const double f = 20.0 * std::pow (1000.0, (double) i / (numPoints - 1));
                v[(size_t) i] += (float) DynamicSpeaker::responseDb (f, dynRate, dynAmount, exc);
            }
            return v;
        };
        const float ref = refOf (combinedDb);
        auto quiet = makePath (withDyn (0.0f), a, ref);
        auto loud  = makePath (withDyn (1.0f), a, ref);

        // Band füllen
        Path band (quiet);
        {
            const auto lv = withDyn (1.0f);
            for (int i = (int) lv.size() - 1; i >= 0; --i)
            {
                const float x = a.getX() + a.getWidth() * (float) i / (float) (lv.size() - 1);
                const float y = jmap (jlimit (-42.0f, 6.0f, lv[(size_t) i] - ref), 6.0f, -42.0f, a.getY(), a.getBottom());
                band.lineTo (x, y);
            }
            band.closeSubPath();
        }
        g.setColour (dynCol.withAlpha (0.13f));
        g.fillPath (band);
        g.setColour (dynCol.withAlpha (0.45f));
        g.strokePath (quiet, PathStrokeType (1.0f));
        g.strokePath (loud,  PathStrokeType (1.0f));

        g.setColour (dynCol);
        g.strokePath (makePath (withDyn (dynExc), a, ref), PathStrokeType (2.0f));

        // Legende
        auto lg = a.reduced (8.0f, 6.0f).removeFromTop (14.0f);
        g.setFont (uiFont (10.5f, true));
        g.drawText ("DYN SPEAKER  " + String (roundToInt (dynAmount * 100.0f)) + "%   Band: leise - laut   Linie: live",
                    lg, Justification::centredRight);
    }

    if (! slotDb.empty())
    {
        Path dashed;
        const float dashes[] = { 3.0f, 3.0f };
        PathStrokeType (1.1f).createDashedStroke (dashed, makePath (slotDb, a, refOf (slotDb)), dashes, 2);
        g.setColour (slotColour.withAlpha (0.55f));
        g.fillPath (dashed);
    }

    paintEq (g, a);

    if (combinedDb.empty() && previewDb.empty())
    {
        g.setColour (C::textDim);
        g.setFont (uiFont (13.0f));
        g.drawText ("Kein IR geladen", a.withTrimmedTop (a.getHeight() * 0.6f), Justification::centred);
    }
}

//==============================================================================
BlendPad::BlendPad (IRBlendAudioProcessor& p)
    : proc (p),
      xAtt (*p.apvts.getParameter ("padX"), [this] (float v) { x = v; repaint(); }),
      yAtt (*p.apvts.getParameter ("padY"), [this] (float v) { y = v; repaint(); })
{
    xAtt.sendInitialUpdate();
    yAtt.sendInitialUpdate();
}

Rectangle<float> BlendPad::padArea() const
{
    const auto b = getLocalBounds().toFloat().reduced (10.0f);
    const float s = jmin (b.getWidth(), b.getHeight());
    return b.withSizeKeepingCentre (s, s);
}

void BlendPad::paint (Graphics& g)
{
    const auto a = padArea();
    const bool padMode = proc.apvts.getRawParameterValue ("padMode")->load() > 0.5f;
    const auto w = proc.getPadWeights();
    auto toPx = [a] (Point<float> n) { return Point<float> (a.getX() + n.x * a.getWidth(), a.getY() + n.y * a.getHeight()); };

    g.setColour (C::bg);
    g.fillEllipse (a);
    g.setColour (C::outline);
    for (float r : { 0.15f, 0.30f, 0.45f })
        g.drawEllipse (Rectangle<float> (a.getWidth() * r * 2, a.getHeight() * r * 2).withCentre (a.getCentre()), 1.0f);

    Path penta;
    for (int i = 0; i < IDs::numSlots; ++i)
    {
        const auto p = toPx (IRDsp::padNode (i));
        if (i == 0) penta.startNewSubPath (p); else penta.lineTo (p);
    }
    penta.closeSubPath();
    g.setColour (C::outline.brighter (0.2f));
    g.strokePath (penta, PathStrokeType (1.0f));

    const auto puck = toPx (IRDsp::padConstrain ({ x, y })); // auch bei Automation außerhalb

    for (int i = 0; i < IDs::numSlots; ++i)
    {
        const auto p = toPx (IRDsp::padNode (i));
        const bool has = proc.slotHasIR (i);
        const auto col = C::slot (i).withAlpha (has ? 1.0f : 0.25f);

        if (padMode && w[(size_t) i] > 0.0f)
        {
            g.setColour (col.withAlpha (0.25f + 0.75f * w[(size_t) i]));
            g.drawLine (Line<float> (puck, p), 1.0f + 5.0f * w[(size_t) i]);
        }

        const float r = 11.0f + 14.0f * (padMode ? w[(size_t) i] : (has ? 0.4f : 0.0f));
        g.setColour (col.withAlpha (has ? 0.25f : 0.1f));
        g.fillEllipse (Rectangle<float> (r * 2, r * 2).withCentre (p));
        g.setColour (col);
        g.drawEllipse (Rectangle<float> (r * 2, r * 2).withCentre (p), proc.selectedSlot == i ? 2.5f : 1.2f);
        g.setFont (uiFont (13.0f, true));
        g.drawText (String (i + 1), Rectangle<float> (24, 18).withCentre (p), Justification::centred);

        if (has)
        {
            g.setFont (uiFont (10.0f));
            g.setColour (C::textDim);
            const auto dir = (p - a.getCentre()) / (a.getWidth() * 0.38f);
            auto lbl = Rectangle<float> (120, 14).withCentre (p + dir * (r + 14.0f))
                           .constrainedWithin (getLocalBounds().toFloat().reduced (2.0f));
            String txt = proc.getSlotName (i);
            if (padMode) txt << "  " << String (roundToInt (w[(size_t) i] * 100.0f)) << "%";
            g.drawFittedText (txt, lbl.toNearestInt(), Justification::centred, 1);
        }
    }

    if (proc.isAuditioning())
    {
        g.setColour (Colours::black.withAlpha (0.55f));
        g.fillEllipse (a);
        auto t = a.withSizeKeepingCentre (a.getWidth(), 44.0f);
        g.setColour (C::accent);
        g.setFont (uiFont (15.0f, true));
        g.drawText ("AUDITION AKTIV", t.removeFromTop (22.0f), Justification::centred);
        g.setFont (uiFont (11.5f));
        g.setColour (C::text);
        g.drawText ("Mixer & EQ umgangen - AUDITION ausschalten", t, Justification::centred);
        return;
    }

    if (padMode)
    {
        g.setColour (Colours::white.withAlpha (0.12f));
        g.fillEllipse (Rectangle<float> (30, 30).withCentre (puck));
        g.setColour (Colours::white);
        g.fillEllipse (Rectangle<float> (14, 14).withCentre (puck));
        g.setColour (C::accent);
        g.drawEllipse (Rectangle<float> (14, 14).withCentre (puck), 2.0f);
    }
    else
    {
        g.setColour (C::textDim);
        g.setFont (uiFont (12.0f));
        g.drawText (juce::String (juce::CharPointer_UTF8 ("Fader-Modus: Pegel \xc3\xbc""ber die Slot-Fader")), a.withSizeKeepingCentre (a.getWidth(), 20), Justification::centred);
    }
}

void BlendPad::setFromMouse (Point<float> m)
{
    const auto a = padArea();
    const auto n = IRDsp::padConstrain ({ (m.x - a.getX()) / a.getWidth(), (m.y - a.getY()) / a.getHeight() });
    xAtt.setValueAsPartOfGesture (n.x);
    yAtt.setValueAsPartOfGesture (n.y);
}

void BlendPad::mouseDown (const MouseEvent& e)
{
    const auto a = padArea();
    for (int i = 0; i < IDs::numSlots; ++i)
    {
        const auto n = IRDsp::padNode (i);
        const Point<float> p (a.getX() + n.x * a.getWidth(), a.getY() + n.y * a.getHeight());
        if (p.getDistanceFrom (e.position) < 14.0f && onNodeClicked)
        {
            onNodeClicked (i);
            if (! e.mods.isShiftDown()) return;
        }
    }
    if (proc.apvts.getRawParameterValue ("padMode")->load() < 0.5f) return;
    dragging = true;
    xAtt.beginGesture();
    yAtt.beginGesture();
    setFromMouse (e.position);
}

void BlendPad::mouseDrag (const MouseEvent& e)
{
    if (dragging) setFromMouse (e.position);
}

void BlendPad::mouseUp (const MouseEvent&)
{
    if (! dragging) return;
    dragging = false;
    xAtt.endGesture();
    yAtt.endGesture();
}

//==============================================================================
SlotStrip::SlotStrip (IRBlendAudioProcessor& p, int i) : proc (p), index (i)
{
    loadButton.onClick  = [this] { if (onLoad) onLoad (index); };
    clearButton.onClick = [this] { proc.clearSlot (index); if (onSelect) onSelect (index); };
    loadButton.setColour (TextButton::buttonColourId, C::bg);
    onButton.setClickingTogglesState (true);
    polButton.setClickingTogglesState (true);
    onButton.setColour (TextButton::buttonOnColourId, C::slot (i));
    polButton.setTooltip (juce::String (juce::CharPointer_UTF8 ("Polarit\xc3\xa4t invertieren")));

    level.setSliderStyle (Slider::LinearHorizontal);
    level.setTextBoxStyle (Slider::TextBoxRight, false, 66, 18);
    level.setColour (Slider::rotarySliderFillColourId, C::slot (i));
    level.setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);

    for (Component* c : { (Component*) &loadButton, (Component*) &clearButton, (Component*) &onButton, (Component*) &polButton, (Component*) &level })
        addAndMakeVisible (c);

    levelAtt = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (p.apvts, IDs::slot (i, "level"), level);
    onAtt    = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, IDs::slot (i, "on"), onButton);
    polAtt   = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, IDs::slot (i, "pol"), polButton);
}

void SlotStrip::refresh (bool selected, float w)
{
    isSelected = selected;
    weight = w;
    loadButton.setButtonText (proc.slotHasIR (index) ? proc.getSlotName (index) : "+  IR laden...");
    onButton.setEnabled (proc.slotHasIR (index));   // leere Slots: ON ausgegraut
    polButton.setEnabled (proc.slotHasIR (index));
    repaint();
}

void SlotStrip::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (2.0f, 2.0f);
    g.setColour (isSelected ? C::panelHi : C::panel);
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (isSelected ? C::slot (index) : C::outline);
    g.drawRoundedRectangle (r, 5.0f, isSelected ? 2.0f : 1.0f);

    // Farbbalken links + Nummer
    g.setColour (C::slot (index));
    g.fillRoundedRectangle (r.withWidth (5.0f), 2.0f);
    g.setFont (uiFont (15.0f, true));
    g.drawText (String (index + 1), Rectangle<float> (r.getX() + 6.0f, r.getY(), 22.0f, r.getHeight()), Justification::centred);

    // Blend-Anteil rechts
    if (proc.slotHasIR (index))
    {
        g.setColour (C::textDim);
        g.setFont (uiFont (11.0f));
        const bool padMode = proc.apvts.getRawParameterValue ("padMode")->load() > 0.5f;
        g.drawText (padMode ? String (roundToInt (weight * 100.0f)) + "%" : String ("-"),
                    r.removeFromRight (46.0f).reduced (4.0f, 0.0f), Justification::centredRight);
    }
}

void SlotStrip::resized()
{
    auto r = getLocalBounds().reduced (6, 6);
    r.removeFromLeft (26);                         // Nummer
    r.removeFromRight (44);                        // Blend-Anteil
    loadButton.setBounds (r.removeFromLeft (180));
    r.removeFromLeft (3);
    clearButton.setBounds (r.removeFromLeft (24));
    r.removeFromLeft (8);
    onButton.setBounds (r.removeFromLeft (40));
    r.removeFromLeft (3);
    polButton.setBounds (r.removeFromLeft (28));
    r.removeFromLeft (8);
    level.setBounds (r);
}

void SlotStrip::mouseDown (const MouseEvent&)
{
    if (onSelect) onSelect (index);
}

//==============================================================================
SlotEditor::SlotEditor (IRBlendAudioProcessor& p) : proc (p)
{
    for (auto* k : { &pan, &delay })
    {
        k->slider.setTextBoxStyle (Slider::TextBoxRight, false, 66, 18);
        k->label.setJustificationType (Justification::centredLeft);
        addAndMakeVisible (k);
    }
    polButton.setClickingTogglesState (true);
    addAndMakeVisible (polButton);
    setSlot (0);
}

void SlotEditor::setSlot (int i)
{
    slot = i;
    const auto c = C::slot (i);
    struct { Knob* k; const char* id; } map[] = { { &pan, "pan" }, { &delay, "delay" } };
    for (auto& m : map)
    {
        m.k->slider.setColour (Slider::rotarySliderFillColourId, c);
        m.k->attach (proc.apvts, IDs::slot (i, m.id));
    }
    polAtt.reset();
    polAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, IDs::slot (i, "pol"), polButton);
    polButton.setColour (TextButton::buttonOnColourId, c);
    repaint();
}

void SlotEditor::paint (Graphics& g)
{
    drawPanel (g, getLocalBounds(), {});
    auto head = getLocalBounds().reduced (16, 10).removeFromTop (20);
    g.setColour (C::slot (slot));
    g.fillEllipse (head.removeFromLeft (12).toFloat().withSizeKeepingCentre (10, 10));
    head.removeFromLeft (8);
    g.setColour (C::text);
    g.setFont (uiFont (13.0f, true));
    const auto name = proc.slotHasIR (slot) ? proc.getSlotName (slot) : String ("leer");
    g.drawText ("SLOT " + String (slot + 1) + "  -  " + name, head, Justification::centredLeft);


}

void SlotEditor::resized()
{
    auto r = getLocalBounds().reduced (12, 8);
    auto head = r.removeFromTop (24);
    polButton.setBounds (head.removeFromRight (110).reduced (0, 1));
    pan.setBounds (r.removeFromLeft (125).reduced (2, 0));
    r.removeFromLeft (30);
    delay.setBounds (r.removeFromLeft (125).reduced (2, 0));
}

//==============================================================================
LibraryPanel::LibraryPanel (IRBlendAudioProcessor& p) : proc (p)
{
    folderButton.onClick = [this]
    {
        chooser = std::make_unique<FileChooser> (juce::String (juce::CharPointer_UTF8 ("IR-Ordner w\xc3\xa4hlen")), proc.library->getRootFolder());
        chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectDirectories, [this] (const FileChooser& fc)
        {
            if (fc.getResult().isDirectory())
            {
                proc.library->setRootFolder (fc.getResult());
                refreshList();
            }
        });
    };
    rescanButton.onClick = [this] { proc.library->rescan(); refreshList(); };

    search.setTextToShowWhenEmpty ("Suchen (z.B. V30 SM57)", C::textDim);
    search.onTextChange = [this] { refreshList(); };

    auto setFilter = [this] (IRLibrary::Filter f) { filter = f; refreshList(); };
    allButton.onClick    = [=] { setFilter (IRLibrary::Filter::all); };
    favButton.onClick    = [=] { setFilter (IRLibrary::Filter::favourites); };
    recentButton.onClick = [=] { setFilter (IRLibrary::Filter::recent); };
    for (auto* b : { &allButton, &favButton, &recentButton })
    {
        b->setRadioGroupId (101);
        b->setClickingTogglesState (true);
    }
    allButton.setToggleState (true, dontSendNotification);
    hideDup.onClick = [this] { refreshList(); };

    list.setRowHeight (24);
    list.setColour (ListBox::backgroundColourId, C::bg);

    prevButton.onClick = [this] { step (-1); };
    nextButton.onClick = [this] { step (1); };
    loadButton.onClick = [this] { if (auto f = getSelectedFile(); f.existsAsFile() && onLoadRequest) onLoadRequest (f); };
    countLabel.setColour (Label::textColourId, C::textDim);
    countLabel.setFont (uiFont (11.0f));

    for (Component* c : { (Component*) &folderButton, (Component*) &rescanButton, (Component*) &search, (Component*) &allButton,
                          (Component*) &favButton, (Component*) &recentButton, (Component*) &hideDup, (Component*) &list,
                          (Component*) &prevButton, (Component*) &nextButton, (Component*) &loadButton, (Component*) &countLabel })
        addAndMakeVisible (c);

    proc.library->ensureScanned();
    refreshList();
}

void LibraryPanel::poll()
{
    if (proc.library->getVersion() != lastVersion)
        refreshList();
}

void LibraryPanel::refreshList()
{
    const auto selected = getSelectedFile();
    rows = proc.library->getFiltered (search.getText(), filter, hideDup.getToggleState());
    list.updateContent();
    list.repaint();
    int newRow = -1;
    for (int i = 0; i < (int) rows.size(); ++i)
        if (rows[(size_t) i].file == selected) { newRow = i; break; }
    if (newRow >= 0) list.selectRow (newRow, false, true);
    else             list.deselectAllRows();

    lastVersion = proc.library->getVersion();
    const auto root = proc.library->getRootFolder();
    String info;
    if (! root.isDirectory())              info = "Kein Ordner gew" + String (CharPointer_UTF8 ("\xc3\xa4")) + "hlt";
    else if (proc.library->isScanning())   info = "Scanne... " + String (proc.library->size()) + " IRs";
    else
    {
        info = String ((int) rows.size()) + " / " + String (proc.library->size()) + " IRs  -  " + root.getFileName();
        if (hideDup.getToggleState() && ! proc.library->duplicatesReady()) info << "  (pr" << String (CharPointer_UTF8 ("\xc3\xbc")) << "fe Duplikate...)";
    }
    countLabel.setText (info, dontSendNotification);
}

File LibraryPanel::getSelectedFile() const
{
    const int r = list.getSelectedRow();
    if (! isPositiveAndBelow (r, (int) rows.size())) return {};
    return rows[(size_t) r].file;
}

void LibraryPanel::step (int delta)
{
    if (rows.empty()) return;
    const int r = jlimit (0, (int) rows.size() - 1, list.getSelectedRow() + delta);
    list.selectRow (r);
}

void LibraryPanel::paint (Graphics& g)
{
    drawPanel (g, getLocalBounds(), "IR LIBRARY");
}

void LibraryPanel::resized()
{
    auto r = getLocalBounds().reduced (14, 10);
    r.removeFromTop (22);
    auto row = r.removeFromTop (26);
    rescanButton.setBounds (row.removeFromRight (50));
    row.removeFromRight (6);
    folderButton.setBounds (row);
    r.removeFromTop (6);
    search.setBounds (r.removeFromTop (26));
    r.removeFromTop (6);
    row = r.removeFromTop (24);
    const int bw = row.getWidth() / 3;
    allButton.setBounds (row.removeFromLeft (bw).reduced (1, 0));
    favButton.setBounds (row.removeFromLeft (bw).reduced (1, 0));
    recentButton.setBounds (row.reduced (1, 0));
    r.removeFromTop (4);
    hideDup.setBounds (r.removeFromTop (22));
    r.removeFromTop (4);

    auto bottom = r.removeFromBottom (28);
    prevButton.setBounds (bottom.removeFromLeft (32));
    bottom.removeFromLeft (4);
    nextButton.setBounds (bottom.removeFromLeft (32));
    bottom.removeFromLeft (6);
    loadButton.setBounds (bottom);
    countLabel.setBounds (r.removeFromBottom (20));
    r.removeFromBottom (4);
    list.setBounds (r);
}

void LibraryPanel::paintListBoxItem (int row, Graphics& g, int w, int h, bool selected)
{
    if (! isPositiveAndBelow (row, (int) rows.size())) return;
    const auto& e = rows[(size_t) row];
    if (selected)
    {
        g.setColour (C::accent.withAlpha (0.22f));
        g.fillRect (0, 0, w, h);
        g.setColour (C::accent);
        g.fillRect (0, 0, 3, h);
    }
    const bool fav = proc.library->isFavourite (e.file);
    g.setColour (fav ? C::accent : C::outline);
    g.setFont (uiFont (14.0f));
    g.drawText (fav ? String (CharPointer_UTF8 ("\xe2\x98\x85")) : String (CharPointer_UTF8 ("\xe2\x98\x86")), 4, 0, 20, h, Justification::centred);

    g.setColour (C::text);
    g.setFont (uiFont (12.5f));
    g.drawText (e.name, 28, 0, w - 32, h, Justification::centredLeft, true);
}

String LibraryPanel::getTooltipForRow (int row)
{
    if (! isPositiveAndBelow (row, (int) rows.size())) return {};
    const auto& e = rows[(size_t) row];
    return e.subFolder.isNotEmpty() ? e.subFolder + " / " + e.name : e.name;
}

void LibraryPanel::listBoxItemClicked (int row, const MouseEvent& e)
{
    if (e.x < 26 && isPositiveAndBelow (row, (int) rows.size()))
    {
        proc.library->toggleFavourite (rows[(size_t) row].file);
        if (filter == IRLibrary::Filter::favourites) refreshList();
        list.repaint();
    }
}

void LibraryPanel::listBoxItemDoubleClicked (int row, const MouseEvent&) { returnKeyPressed (row); }

void LibraryPanel::returnKeyPressed (int row)
{
    if (isPositiveAndBelow (row, (int) rows.size()) && onLoadRequest)
        onLoadRequest (rows[(size_t) row].file);
}


void LibraryPanel::selectedRowsChanged (int)
{
    if (onSelectionChanged) onSelectionChanged (getSelectedFile());
}

//==============================================================================
IRBlendAudioProcessorEditor::IRBlendAudioProcessorEditor (IRBlendAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p), library (p), pad (p), slotEditor (p)
{
    setLookAndFeel (&lnf);

    inKnob.attach (p.apvts, "in");
    dynKnob.attach (p.apvts, "dyn");
    mixKnob.attach (p.apvts, "mix");
    outKnob.attach (p.apvts, "out");
    lenKnob.attach (p.apvts, "len");
    dynKnob.slider.setColour (Slider::rotarySliderFillColourId, Colour (0xff3bc6c0));
    for (auto* k : { &inKnob, &dynKnob, &mixKnob, &outKnob, &lenKnob }) addAndMakeVisible (k);

    auditionButton.setClickingTogglesState (true);
    auditionButton.setTooltip (juce::String (juce::CharPointer_UTF8 ("Ausgew\xc3\xa4hltes Library-IR solo anh\xc3\xb6ren, ohne den Blend zu ver\xc3\xa4ndern")));
    auditionButton.setToggleState (proc.isAuditioning(), dontSendNotification); // Zustand nach erneutem Öffnen übernehmen
    auditionButton.onClick = [this]
    {
        proc.setAudition (auditionButton.getToggleState(), library.getSelectedFile());
        repaint();
        pad.repaint();
    };
    exportButton.onClick = [this] { showExportMenu(); };
    presetButton.onClick = [this] { showPresetMenu(); };
    clipLed.setTooltip (String::fromUTF8 ("Leuchtet rot, wenn der Ausgang 0 dBFS \xc3\xbc""berschreitet. Abhilfe: OUTPUT absenken."));
    addAndMakeVisible (clipLed);
    presetLabel.setJustificationType (Justification::centred);
    presetLabel.setFont (uiFont (12.0f, true));
    presetLabel.setColour (Label::textColourId, C::accent);
    addAndMakeVisible (presetButton);
    addAndMakeVisible (presetLabel);
    padModeButton.setClickingTogglesState (true);
    padModeAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "padMode", padModeButton);
    padModeButton.onStateChange = [this] { pad.repaint(); };

    alignButton.setTooltip (String::fromUTF8 ("Phase aller aktiven Slots automatisch am ausgew\xc3\xa4hlten Slot ausrichten"));
    alignButton.onClick = [this]
    {
        alignInfo.setText (proc.autoAlign (proc.selectedSlot), dontSendNotification);
        alignInfoTicks = 25 * 8; // 8 s anzeigen
        slotEditor.setSlot (proc.selectedSlot);
    };
    alignInfo.setJustificationType (Justification::centred);
    alignInfo.setFont (uiFont (11.0f, true));
    alignInfo.setColour (Label::textColourId, C::accent);
    addAndMakeVisible (alignButton);
    addAndMakeVisible (alignInfo);

    for (Component* c : { (Component*) &auditionButton, (Component*) &exportButton, (Component*) &padModeButton,
                          (Component*) &library, (Component*) &pad, (Component*) &response, (Component*) &slotEditor })
        addAndMakeVisible (c);

    for (int i = 0; i < IDs::numSlots; ++i)
    {
        auto* s = strips.add (new SlotStrip (p, i));
        s->onSelect = [this] (int idx) { selectSlot (idx); };
        s->onLoad   = [this] (int idx) { selectSlot (idx); loadIntoSlotWithChooser (idx); };
        addAndMakeVisible (s);
    }

    pad.onNodeClicked = [this] (int i) { selectSlot (i); };
    library.onSelectionChanged = [this] (const File& f)
    {
        updatePreview (f);
        if (auditionButton.getToggleState()) proc.setAudition (true, f);
    };
    library.onLoadRequest = [this] (const File& f)
    {
        if (proc.loadSlotFile (proc.selectedSlot, f))
        {
            if (auditionButton.getToggleState())
            {
                auditionButton.setToggleState (false, dontSendNotification);
                proc.setAudition (false, {});
            }
            library.refreshList();
        }
    };

    setSize (1240, 820);
    selectSlot (proc.selectedSlot);
    startTimerHz (25);
}

IRBlendAudioProcessorEditor::~IRBlendAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void IRBlendAudioProcessorEditor::selectSlot (int i)
{
    proc.selectedSlot = i;
    slotEditor.setSlot (i);
    response.setTarget (&proc, i);
    lastRenderCounter = -1; // Ansicht neu aufbauen
}

void IRBlendAudioProcessorEditor::loadIntoSlotWithChooser (int i)
{
    chooser = std::make_unique<FileChooser> (juce::String (juce::CharPointer_UTF8 ("IR f\xc3\xbcr Slot ")) + String (i + 1) + " laden", proc.library->getRootFolder(), "*.wav;*.aif;*.aiff");
    chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [this, i] (const FileChooser& fc)
    {
        if (fc.getResult().existsAsFile())
        {
            if (! proc.loadSlotFile (i, fc.getResult()))
                AlertWindow::showMessageBoxAsync (MessageBoxIconType::WarningIcon, "Fehler", "Datei konnte nicht gelesen werden.");
        }
    });
}

void IRBlendAudioProcessorEditor::updatePreview (const File& f)
{
    if (f.existsAsFile() && proc.readIRFile (f, previewIR, previewRate))
        response.setPreview (&previewIR, previewRate);
    else
        response.setPreview (nullptr, 48000.0);
}

void IRBlendAudioProcessorEditor::ClipLed::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    const bool clip = hold > 0;
    g.setColour (clip ? Colour (0xffe5484d) : C::bg);
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (clip ? Colour (0xffe5484d).brighter (0.3f) : C::outline);
    g.drawRoundedRectangle (r, 3.0f, 1.0f);
    g.setColour (clip ? Colours::white : C::textDim);
    g.setFont (uiFont (9.5f, true));
    g.drawText (clip ? "CLIP +" + String (peakDb, 1) : String ("CLIP"), r, Justification::centred);
}

void IRBlendAudioProcessorEditor::afterPresetChange()
{
    selectSlot (proc.selectedSlot);
    library.refreshList();
    repaint();
}

void IRBlendAudioProcessorEditor::showPresetMenu()
{
    const auto folder = IRBlendAudioProcessor::getPresetFolder();
    presetFiles = folder.findChildFiles (File::findFiles, false, "*.irbpreset");
    presetFiles.sort();

    PopupMenu m;
    m.addSectionHeader ("Presets");
    if (presetFiles.isEmpty())
        m.addItem (99, "(noch keine Presets gespeichert)", false);
    for (int i = 0; i < presetFiles.size(); ++i)
        m.addItem (100 + i, presetFiles[i].getFileNameWithoutExtension(), true,
                   presetFiles[i].getFileNameWithoutExtension() == proc.getPresetName());
    m.addSeparator();
    m.addItem (1, "Speichern  (" + (proc.getPresetName().isNotEmpty() ? proc.getPresetName() : String ("-")) + ")",
               proc.getPresetName().isNotEmpty());
    m.addItem (2, "Speichern unter...");
    m.addItem (3, "Aus Datei laden...");
    m.addItem (4, String::fromUTF8 ("Preset-Ordner \xc3\xb6""ffnen"));
    m.addSeparator();
    m.addItem (5, String::fromUTF8 ("Initialisieren (alles zur\xc3\xbc""cksetzen)"));

    m.showMenuAsync (PopupMenu::Options().withTargetComponent (&presetButton), [this, folder] (int r)
    {
        auto fail = [] (const String& msg) { AlertWindow::showMessageBoxAsync (MessageBoxIconType::WarningIcon, "Preset", msg); };

        if (r >= 100 && r - 100 < presetFiles.size())
        {
            if (proc.loadPreset (presetFiles[r - 100])) afterPresetChange();
            else fail ("Preset konnte nicht geladen werden.");
        }
        else if (r == 1)
        {
            if (! proc.savePreset (folder.getChildFile (proc.getPresetName())))
                fail ("Preset konnte nicht gespeichert werden.");
        }
        else if (r == 2)
        {
            chooser = std::make_unique<FileChooser> ("Preset speichern", folder.getChildFile ("Neues Preset.irbpreset"), "*.irbpreset");
            chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::warnAboutOverwriting, [this, fail] (const FileChooser& fc)
            {
                if (fc.getResult() == File()) return;
                if (! proc.savePreset (fc.getResult())) fail ("Preset konnte nicht gespeichert werden.");
                presetLabel.setText (proc.getPresetName(), dontSendNotification);
            });
        }
        else if (r == 3)
        {
            chooser = std::make_unique<FileChooser> ("Preset laden", folder, "*.irbpreset");
            chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [this, fail] (const FileChooser& fc)
            {
                if (! fc.getResult().existsAsFile()) return;
                if (proc.loadPreset (fc.getResult())) afterPresetChange();
                else fail ("Preset konnte nicht geladen werden.");
            });
        }
        else if (r == 4)
        {
            folder.startAsProcess();
        }
        else if (r == 5)
        {
            AlertWindow::showAsync (MessageBoxOptions()
                                      .withIconType (MessageBoxIconType::QuestionIcon)
                                      .withTitle ("Initialisieren")
                                      .withMessage (String::fromUTF8 ("Alle Slots leeren und alle Regler auf Standard zur\xc3\xbc""cksetzen?"))
                                      .withButton ("OK")
                                      .withButton ("Abbrechen"),
                                    [this] (int result)
                                    {
                                        if (result != 1) return;
                                        proc.initialiseAll();
                                        afterPresetChange();
                                    });
        }
    });
}

void IRBlendAudioProcessorEditor::showExportMenu()
{
    PopupMenu m;
    m.addSectionHeader ("Blend als WAV exportieren (mono, 24 Bit)");
    for (int i = 0; i < (int) std::size (exportPresets); ++i)
        m.addItem (i + 1, exportPresets[i].name);

    m.showMenuAsync (PopupMenu::Options().withTargetComponent (&exportButton), [this] (int r)
    {
        if (r <= 0) return;
        const auto preset = exportPresets[r - 1];
        const auto start = proc.library->getRootFolder().isDirectory() ? proc.library->getRootFolder()
                                                                       : File::getSpecialLocation (File::userDocumentsDirectory);
        chooser = std::make_unique<FileChooser> ("Blend exportieren", start.getChildFile ("IRBlend.wav"), "*.wav");
        chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::warnAboutOverwriting, [this, preset] (const FileChooser& fc)
        {
            auto f = fc.getResult();
            if (f == File()) return;
            f = f.withFileExtension ("wav");
            String err;
            if (proc.exportBlend (f, preset, err))
                AlertWindow::showMessageBoxAsync (MessageBoxIconType::InfoIcon, "Export", "Gespeichert:\n" + f.getFullPathName());
            else
                AlertWindow::showMessageBoxAsync (MessageBoxIconType::WarningIcon, "Export fehlgeschlagen", err);
        });
    });
}

void IRBlendAudioProcessorEditor::updateViews()
{
    const int sel = proc.selectedSlot;
    const auto w = proc.getPadWeights();
    for (int i = 0; i < IDs::numSlots; ++i)
        strips[i]->refresh (i == sel, w[(size_t) i]);

    const bool has = proc.getRenderedMono().getMagnitude (0, proc.getRenderedMono().getNumSamples()) > 0.0f;
    const bool slotHas = proc.slotHasIR (sel) && proc.getSlotRendered (sel).getMagnitude (0, proc.getSlotRendered (sel).getNumSamples()) > 0.0f;
    response.setCurves (has ? &proc.getRenderedMono() : nullptr,
                        slotHas && ! proc.isAuditioning() ? &proc.getSlotRendered (sel) : nullptr,
                        C::slot (sel), proc.getRenderRate());
    pad.repaint();
    slotEditor.repaint();
}

// Unter Windows den Software-Renderer statt Direct2D verwenden (robuster in manchen Hosts/Grafiktreibern)
void IRBlendAudioProcessorEditor::applyRenderer()
{
   #if JUCE_WINDOWS
    if (auto* peer = getPeer())
    {
        const int sw = peer->getAvailableRenderingEngines().indexOf ("Software Renderer");
        if (sw >= 0 && peer->getCurrentRenderingEngine() != sw)
            peer->setCurrentRenderingEngine (sw);
    }
   #endif
}

void IRBlendAudioProcessorEditor::timerCallback()
{
    applyRenderer();
    library.poll();
    response.setDyn (proc.getDynAmount(), proc.getDynExcursion(), proc.getRenderRate());
    response.setEq (proc.getSlotEq (proc.selectedSlot), C::slot (proc.selectedSlot), proc.getRenderRate(), proc.slotHasIR (proc.selectedSlot));
    {
        const auto name = proc.getPresetName().isNotEmpty() ? proc.getPresetName() : String ("(kein Preset)");
        if (presetLabel.getText() != name) presetLabel.setText (name, dontSendNotification);
    }

    // CLIP-Anzeige: Spitzen über 0 dBFS 3 s lang anzeigen
    {
        const float pk = proc.takeOutputPeak();
        if (pk > 1.0f)
        {
            const float db = Decibels::gainToDecibels (pk);
            clipLed.peakDb = clipLed.hold > 0 ? jmax (clipLed.peakDb, db) : db;
            clipLed.hold = 25 * 3;
            clipLed.repaint();
        }
        else if (clipLed.hold > 0 && --clipLed.hold == 0)
        {
            clipLed.repaint();
        }
    }

    // Audition-Button immer mit dem tatsächlichen Zustand synchron halten
    if (auditionButton.getToggleState() != proc.isAuditioning())
    {
        auditionButton.setToggleState (proc.isAuditioning(), dontSendNotification);
        repaint();
        pad.repaint();
    }

    if (alignInfoTicks > 0 && --alignInfoTicks == 0)
        alignInfo.setText ({}, dontSendNotification);

    if (proc.getRenderCounter() != lastRenderCounter)
    {
        lastRenderCounter = proc.getRenderCounter();
        updateViews();
    }
}

void IRBlendAudioProcessorEditor::paint (Graphics& g)
{
    g.fillAll (C::bg);

    // Kopfzeile
    auto t = topBar.toFloat().reduced (4.0f);
    g.setGradientFill (ColourGradient (C::panelHi, 0, t.getY(), C::panel, 0, t.getBottom(), false));
    g.fillRoundedRectangle (t, 6.0f);
    g.setColour (C::outline);
    g.drawRoundedRectangle (t, 6.0f, 1.0f);

    auto title = topBar.reduced (22, 18).removeFromLeft (260);
    g.setColour (C::text);
    g.setFont (uiFont (26.0f, true));
    g.drawText ("IRBLEND", title.removeFromTop (32), Justification::bottomLeft);
    g.setColour (C::accent);
    g.setFont (uiFont (12.0f, true));
    g.drawText ("S T U D I O   -   IR LOADER & BLENDER", title, Justification::topLeft);

    drawPanel (g, centerCol, "BLEND MIXER");
    drawPanel (g, freqCol, "FREQUENZGANG");
    drawPanel (g, slotListArea, "SLOTS");

    if (proc.isAuditioning())
    {
        g.setColour (C::accent);
        g.setFont (uiFont (11.0f, true));
        g.drawText ("AUDITION AKTIV - Blend umgangen", freqCol.reduced (18, 10).removeFromTop (16), Justification::centredRight);
    }
}

void IRBlendAudioProcessorEditor::resized()
{
    // Variante A: Bibliothek links (volle Höhe), Frequenzgang breit rechts oben,
    // darunter Blend-Pad | Slot-Editor + Slot-Liste
    auto r = getLocalBounds().reduced (6);
    topBar = r.removeFromTop (92);
    leftCol = r.removeFromLeft (290);
    freqCol = r.removeFromTop (350);
    centerCol = r.removeFromLeft (380);
    auto right = r;
    slotEdArea = right.removeFromTop (slotEditorHeight);
    slotListArea = right;

    // Kopfzeile
    auto tb = topBar.reduced (14, 6);
    tb.removeFromLeft (260);
    auto btns = tb.removeFromRight (170);
    auto presetArea = tb.removeFromRight (180).reduced (8, 0);
    presetButton.setBounds (presetArea.removeFromTop (presetArea.getHeight() / 2).reduced (2, 4));
    presetLabel.setBounds (presetArea.reduced (0, 4));
    for (auto* k : { &inKnob, &dynKnob, &lenKnob, &mixKnob, &outKnob })
        k->setBounds (tb.removeFromLeft (92));
    clipLed.setBounds (outKnob.getRight() + 2, outKnob.getY() + 30, 66, 18);
    auditionButton.setBounds (btns.removeFromTop (btns.getHeight() / 2).reduced (2, 4));
    exportButton.setBounds (btns.reduced (2, 4));

    library.setBounds (leftCol);

    response.setBounds (freqCol.reduced (8).withTrimmedTop (24));

    auto c = centerCol.reduced (8);
    auto ch = c.removeFromTop (30);
    padModeButton.setBounds (ch.removeFromRight (100).reduced (4, 4).translated (0, 2));
    alignButton.setBounds (ch.removeFromRight (104).reduced (4, 4).translated (0, 2));
    alignInfo.setBounds (c.removeFromBottom (34));
    pad.setBounds (c);

    slotEditor.setBounds (slotEdArea);

    auto list = slotListArea.reduced (8).withTrimmedTop (22);
    const int rh = list.getHeight() / IDs::numSlots;
    for (auto* st : strips) st->setBounds (list.removeFromTop (rh));
}
