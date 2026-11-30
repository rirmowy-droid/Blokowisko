#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "SynthProcessor.h"

/** Pole, z ktorego przeciaga sie plik MIDI do piano rolla. */
class SynthDragBox : public juce::Component, public juce::SettableTooltipClient
{
public:
    juce::String text;
    std::function<juce::File()> makeFile;
    void paint (juce::Graphics& g) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent&) override { dragging = false; }
    void mouseEnter (const juce::MouseEvent&) override { hover = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hover = false; repaint(); }
private:
    bool dragging = false, hover = false;
};

class SynthEditor : public juce::AudioProcessorEditor, public juce::DragAndDropContainer, private juce::Timer
{
public:
    explicit SynthEditor (SynthProcessor&);
    ~SynthEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void updateHint();

    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    struct Knob
    {
        juce::Slider s { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
        juce::Label label;
        std::unique_ptr<SliderAtt> att;
    };
    struct Panel { juce::String title; juce::Rectangle<int> r; };

    void knob (const char* id, const char* label, const char* tip);
    juce::ComboBox& combo (const char* id, const char* tip);
    juce::ToggleButton& toggle (const char* id, const char* text, const char* tip);
    void place (const char* id, int x, int y);

    SynthProcessor& proc;
    juce::LookAndFeel_V4 lnf;
    juce::TooltipWindow tooltips { this, 500 };

    juce::Label title, hint, info, howTo;
    juce::ComboBox presetBox;
    juce::TextButton playButton, saveButton { pl ("Zapisz MIDI (akordy + bas)…") }, exportButton { pl ("Eksportuj bibliotekę…") };
    std::unique_ptr<ButtonAtt> runAtt;
    juce::Slider tempo { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight };
    std::unique_ptr<SliderAtt> tempoAtt;
    SynthDragBox dragChords, dragBass;
    std::unique_ptr<juce::FileChooser> chooser;

    std::map<juce::String, std::unique_ptr<Knob>> knobs;
    std::map<juce::String, std::unique_ptr<juce::ComboBox>> combos;
    std::map<juce::String, std::unique_ptr<juce::ToggleButton>> toggles;
    std::vector<std::unique_ptr<ComboAtt>> comboAtts;
    std::vector<std::unique_ptr<ButtonAtt>> buttonAtts;
    std::vector<Panel> panels;
    std::map<juce::String, juce::Rectangle<int>> captions;

    juce::StringArray chordNames;
    juce::Rectangle<int> chordArea;
    int lastChord = -2, lastPreset = -1;
    bool lastRun = false;
};
