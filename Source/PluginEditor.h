#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

namespace Colours_
{
    const juce::Colour bg       { 0xff15171b };
    const juce::Colour panel    { 0xff1f2228 };
    const juce::Colour panelHi  { 0xff2a2e36 };
    const juce::Colour outline  { 0xff363b45 };
    const juce::Colour text     { 0xffd9dde4 };
    const juce::Colour textDim  { 0xff8a919e };
    const juce::Colour accent   { 0xfff0a23b };
    inline juce::Colour slot (int i)
    {
        static const juce::Colour c[] = { juce::Colour (0xfff0a23b), juce::Colour (0xff3bc6c0), juce::Colour (0xffa98bf2),
                                          juce::Colour (0xff8fd14f), juce::Colour (0xffef6b8a) };
        return c[i % 5];
    }
}

//==============================================================================
class IRLookAndFeel : public juce::LookAndFeel_V4
{
public:
    IRLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float minP, float maxP,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool over, bool down) override;
    juce::Font getTextButtonFont (juce::TextButton&, int h) override;
};

//==============================================================================
struct Knob : public juce::Component
{
    Knob (const juce::String& name, juce::Colour c = Colours_::accent);
    void resized() override;
    void attach (juce::AudioProcessorValueTreeState& s, const juce::String& id);

    juce::Slider slider;
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};

//==============================================================================
class ResponseView : public juce::Component
{
public:
    void setCurves (const juce::AudioBuffer<float>* combined, const juce::AudioBuffer<float>* slot, juce::Colour slotColour, double rate);
    void setPreview (const juce::AudioBuffer<float>* ir, double rate);
    void setDyn (float amount, float excursion, double rate);
    void setEq (const SlotSettings& s, juce::Colour c, double rate, bool slotLoaded);
    void setTarget (IRBlendAudioProcessor* p, int slotIndex) { proc = p; slot = slotIndex; hovered = -1; repaint(); }
    void paint (juce::Graphics&) override;

    // EQ-Punkte mit der Maus verschieben
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void modifierKeysChanged (const juce::ModifierKeys&) override;

private:
    void grab (int index, juce::Point<float> pos);
    void release();
    void applyMove (juce::Point<float> pos);
    struct HitNode { juce::Point<float> pos; const char* name; const char* freqId; const char* gainId; const char* qId; const char* slopeId; };
    float wheelAccum = 0.0f;
    std::vector<HitNode> hitNodes;
    int hovered = -1, dragging = -1;
    float startFreq = 0, startGain = 0;
    juce::Point<float> startMouse;
    juce::Rectangle<float> plotArea;
    IRBlendAudioProcessor* proc = nullptr;
    int slot = 0;
    int findNode (juce::Point<float> p) const;
    juce::RangedAudioParameter* param (const char* id) const;
    void refreshEqFromProcessor();

    static std::vector<float> analyse (const juce::AudioBuffer<float>& ir, double rate);
    juce::Path makePath (const std::vector<float>& db, juce::Rectangle<float> area, float ref) const;
    std::vector<float> combinedDb, slotDb, previewDb;
    float dynAmount = 0.0f, dynExc = 0.0f;
    SlotSettings eqSettings;
    juce::Colour eqColour;
    double eqRate = 48000.0;
    bool eqLoaded = false, eqValid = false;
    void paintEq (juce::Graphics& g, juce::Rectangle<float> a);
    double dynRate = 48000.0;
    juce::Colour slotColour;
    static constexpr int numPoints = 240;
};

//==============================================================================
class BlendPad : public juce::Component
{
public:
    explicit BlendPad (IRBlendAudioProcessor& p);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    std::function<void (int)> onNodeClicked;

private:
    juce::Rectangle<float> padArea() const;
    void setFromMouse (juce::Point<float>);
    IRBlendAudioProcessor& proc;
    juce::ParameterAttachment xAtt, yAtt;
    float x = 0.5f, y = 0.5f;
    bool dragging = false;
};

//==============================================================================
class SlotStrip : public juce::Component
{
public:
    SlotStrip (IRBlendAudioProcessor& p, int index);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void refresh (bool selected, float weight);

    std::function<void (int)> onSelect, onLoad;

private:
    IRBlendAudioProcessor& proc;
    const int index;
    bool isSelected = false;
    float weight = 0.0f;
    juce::TextButton loadButton, clearButton { "x" }, onButton { "ON" }, polButton { juce::String (juce::CharPointer_UTF8 ("\xc3\x98")) };
    juce::Slider level;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> levelAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> onAtt, polAtt;
};

//==============================================================================
class SlotEditor : public juce::Component
{
public:
    explicit SlotEditor (IRBlendAudioProcessor& p);
    void setSlot (int i);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    IRBlendAudioProcessor& proc;
    int slot = 0;
    Knob pan { "PAN" }, delay { "PHASE SHIFT" };
    juce::TextButton polButton { juce::String (juce::CharPointer_UTF8 ("POLARITY \xc3\x98")) };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> polAtt;
};

//==============================================================================
class LibraryPanel : public juce::Component, private juce::ListBoxModel
{
public:
    explicit LibraryPanel (IRBlendAudioProcessor& p);
    void paint (juce::Graphics&) override;
    void resized() override;
    void refreshList();
    void poll();
    juce::File getSelectedFile() const;
    void step (int delta);

    std::function<void (const juce::File&)> onSelectionChanged, onLoadRequest;

private:
    int getNumRows() override { return (int) rows.size(); }
    void paintListBoxItem (int row, juce::Graphics&, int w, int h, bool selected) override;
    void listBoxItemClicked (int row, const juce::MouseEvent&) override;
    void listBoxItemDoubleClicked (int row, const juce::MouseEvent&) override;
    void selectedRowsChanged (int lastRow) override;
    void returnKeyPressed (int row) override;
    juce::String getTooltipForRow (int row) override;

    IRBlendAudioProcessor& proc;
    juce::TextButton folderButton { "Ordner..." }, rescanButton { "Scan" };
    juce::TextEditor search;
    juce::TextButton allButton { "Alle" }, favButton { "Favoriten" }, recentButton { "Zuletzt" };
    juce::ToggleButton hideDup { "Duplikate ausblenden" };
    juce::ListBox list { "IRs", this };
    juce::TextButton prevButton { "<" }, nextButton { ">" }, loadButton { "In Slot laden" };
    juce::Label countLabel;
    std::vector<IRLibrary::Entry> rows;
    int lastVersion = -1;
    IRLibrary::Filter filter = IRLibrary::Filter::all;
    std::unique_ptr<juce::FileChooser> chooser;
};

//==============================================================================
class IRBlendAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit IRBlendAudioProcessorEditor (IRBlendAudioProcessor&);
    ~IRBlendAudioProcessorEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void parentHierarchyChanged() override { applyRenderer(); }
    void applyRenderer();
    void selectSlot (int i);
    void loadIntoSlotWithChooser (int i);
    void updateViews();
    void showExportMenu();
    void showPresetMenu();
    void afterPresetChange();
    void updatePreview (const juce::File&);

    IRBlendAudioProcessor& proc;
    IRLookAndFeel lnf;
    juce::TooltipWindow tooltips { this, 500 };

    Knob inKnob { "INPUT" }, dynKnob { "DYN SPEAKER" }, mixKnob { "MIX" }, outKnob { "OUTPUT" }, lenKnob { "IR LENGTH" };
    juce::TextButton auditionButton { "AUDITION" }, exportButton { "EXPORT WAV" }, padModeButton { "BLEND PAD" },
                     alignButton { "AUTO ALIGN" };
    juce::Label alignInfo;
    juce::TextButton presetButton { "PRESETS" };
    struct ClipLed : juce::Component, juce::SettableTooltipClient
    {
        int hold = 0;
        float peakDb = -100.0f;
        void paint (juce::Graphics&) override;
    } clipLed;
    juce::Label presetLabel;
    juce::Array<juce::File> presetFiles;
    int alignInfoTicks = 0;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> padModeAtt;

    LibraryPanel library;
    BlendPad pad;
    ResponseView response;
    SlotEditor slotEditor;
    juce::OwnedArray<SlotStrip> strips;

    juce::AudioBuffer<float> previewIR;
    double previewRate = 48000.0;
    int lastRenderCounter = -1;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::Rectangle<int> topBar, leftCol, centerCol, freqCol, slotEdArea, slotListArea;
    static constexpr int slotEditorHeight = 96;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (IRBlendAudioProcessorEditor)
};
