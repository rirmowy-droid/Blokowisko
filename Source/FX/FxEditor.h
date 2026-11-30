#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "FxProcessor.h"

class FxEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit FxEditor (FxProcessor&);
    ~FxEditor() override;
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

    Knob* knob (const char* id, const char* label, const char* tip);
    juce::ComboBox* combo (const char* id, const char* tip);

    FxProcessor& proc;
    juce::LookAndFeel_V4 lnf;
    juce::TooltipWindow tooltips { this, 500 };

    juce::Label title, hint;
    juce::ComboBox presetBox;
    juce::ToggleButton cab { pl ("Kolumna") };
    juce::TextButton oldBtn { "OLD SCHOOL" }, newBtn { "MODERN CIEMNY" }, bandBtn { pl ("MODERN ZESPOŁOWY") };
    int lastEra = -1;
    void setEra (int e);
    std::unique_ptr<ButtonAtt> cabAtt;
    std::map<juce::String, std::unique_ptr<Knob>> knobs;
    std::map<juce::String, std::unique_ptr<juce::ComboBox>> combos;
    std::vector<std::unique_ptr<ComboAtt>> comboAtts;
    std::vector<Panel> panels;
    int lastPreset = -1;
};
