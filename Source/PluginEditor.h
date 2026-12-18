#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

namespace lumora::ui
{
namespace Colours
{
    // dusk palette: near-black indigo sky, a blood-red horizon, cold moonlight
    const juce::Colour bg1 { 0xff06050c }, bg2 { 0xff1c0c1c }, panel { 0xff100c19 }, text { 0xffe9e4f5 }, dim { 0xff857c9e };
    const juce::Colour noise { 0xff8796bd }, wobble { 0xff4fb3a5 }, drive { 0xffd8324f }, crush { 0xff7b5cff },
                       grains { 0xffb18cff }, space { 0xff5aa3e0 }, tone { 0xffd6d0ee }, vibe { 0xffc0394f };
}

class Look : public juce::LookAndFeel_V4
{
public:
    Look();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;
};

using APVTS = juce::AudioProcessorValueTreeState;

class Knob : public juce::Component
{
public:
    Knob (APVTS&, const char* paramId, const juce::String& label, juce::Colour accent, bool big = false);
    void resized() override;
    juce::Slider slider;
private:
    juce::Label name;
    std::unique_ptr<APVTS::SliderAttachment> attachment;
    bool isBig;
};

class Choice : public juce::Component
{
public:
    Choice (APVTS&, const char* paramId, const juce::String& label);
    void resized() override;
private:
    juce::Label name;
    juce::ComboBox box;
    std::unique_ptr<APVTS::ComboBoxAttachment> attachment;
};

class Panel : public juce::Component
{
public:
    Panel (APVTS&, const juce::String& title, juce::Colour accent, const char* onParamId, int columns);
    void add (std::unique_ptr<juce::Component> c) { addAndMakeVisible (*c); items.push_back (std::move (c)); }
    void addHeaderToggle (APVTS&, const char* paramId, const juce::String& text);
    void addHeaderChoice (APVTS&, const char* paramId, int width = 78);
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();
private:
    APVTS& state;
    juce::String title;
    juce::Colour accent;
    const char* onId;
    int columns;
    bool lastOn = true;
    juce::ToggleButton power;
    std::unique_ptr<APVTS::ButtonAttachment> powerAttachment;
    std::unique_ptr<juce::ToggleButton> headerToggle;
    std::unique_ptr<APVTS::ButtonAttachment> headerAttachment;
    std::unique_ptr<juce::ComboBox> headerChoice;
    int headerChoiceWidth = 78;
    std::unique_ptr<APVTS::ComboBoxAttachment> headerChoiceAttachment;
    std::vector<std::unique_ptr<juce::Component>> items;
};
} // namespace lumora::ui

class LumoraEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit LumoraEditor (LumoraProcessor&);
    ~LumoraEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void loadPreset (int index);

    LumoraProcessor& proc;
    lumora::ui::Look look;
    std::unique_ptr<lumora::ui::Knob> vibe, mix, out;
    std::vector<std::unique_ptr<lumora::ui::Panel>> panels;
    juce::ComboBox presets;
    juce::TextButton prev { "<" }, next { ">" };
    float glow = 0.0f;
    int shownProgram = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LumoraEditor)
};
