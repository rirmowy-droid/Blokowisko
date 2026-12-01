#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

namespace ui
{
const juce::Colour bg     { 0xff1b1c1e };
const juce::Colour panel  { 0xff27282b };
const juce::Colour cell   { 0xff34363a };
const juce::Colour cellB  { 0xff3e4045 }; // co czwarty krok
const juce::Colour paper  { 0xffe9e4d8 };
const juce::Colour dim    { 0xff9a968c };
const juce::Colour rust   { 0xffd5462c };
}

/** Siatka krokow: 10 instrumentow x do 32 szesnastek. */
class StepGrid : public juce::Component
{
public:
    explicit StepGrid (BlokProcessor& p) : proc (p) {}
    std::function<void (int lane)> onAudition;
    int lastStep = -2;

    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;

    int rowH() const { return getHeight() / blok::kNumLanes; }
    float colW() const { return (float) getWidth() / (float) blok::kMaxSteps; }

private:
    bool cellAt (juce::Point<int> pos, int& lane, int& step) const;
    BlokProcessor& proc;
    uint8_t paintValue = 1;
    int dragLane = -1;
};

/** Pole, z ktorego przeciaga sie MIDI do piano rolla. */
class MidiDragArea : public juce::Component, public juce::SettableTooltipClient
{
public:
    std::function<juce::File()> makeFile;
    void paint (juce::Graphics& g) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent&) override { dragging = false; repaint(); }
    void mouseEnter (const juce::MouseEvent&) override { hover = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hover = false; repaint(); }
private:
    bool dragging = false, hover = false;
};

class BlokEditor : public juce::AudioProcessorEditor,
                   public juce::DragAndDropContainer,
                   private juce::Timer
{
public:
    explicit BlokEditor (BlokProcessor&);
    ~BlokEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void updateTexts();
    void rebuildPatternBox();

    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    struct Knob
    {
        juce::Slider s { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox };
        juce::Label label;
        std::unique_ptr<SliderAtt> att;
    };
    Knob* addKnob (juce::OwnedArray<Knob>& list, const juce::String& id, const juce::String& label, bool withBox);

    BlokProcessor& proc;
    juce::LookAndFeel_V4 lnf;
    juce::TooltipWindow tooltips { this, 500 };

    juce::Label title, machineInfo, patternInfo, sampleInfo, gridHelp;
    juce::ComboBox machineBox, patternBox, lengthBox, barsBox, studioBox, eraBox, consoleBox, tapeTypeBox;
    std::unique_ptr<ComboAtt> eraAtt, consoleAtt, tapeTypeAtt;
    std::unique_ptr<ComboAtt> machineAtt;
    juce::ToggleButton withMachine { pl ("Automat z rytmu") }, seqButton { pl ("Sekwencer gra wzór") };
    std::unique_ptr<ButtonAtt> seqAtt, runAtt;
    juce::TextButton playButton, clearButton { pl ("Wyczyść") }, saveMidiButton { pl ("Zapisz MIDI…") },
                     exportAllButton { pl ("Eksportuj bibliotekę…") }, sampleButton { pl ("Wczytaj folder sampli…") };
    juce::Slider tempo { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight };
    std::unique_ptr<SliderAtt> tempoAtt;

    StepGrid grid;
    MidiDragArea dragArea;
    juce::OwnedArray<juce::TextButton> laneButtons;
    juce::OwnedArray<juce::ToggleButton> muteButtons;
    juce::OwnedArray<ButtonAtt> muteAtts;
    juce::OwnedArray<Knob> laneKnobs, fxKnobs, topKnobs;

    std::unique_ptr<juce::FileChooser> chooser;
    int lastMachine = -1;
    bool lastRun = false;
    juce::Rectangle<int> gridPanel, fxPanel, midiPanel, samplePanel, knobHeader;
};
