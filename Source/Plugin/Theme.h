#pragma once
#include <JuceHeader.h>

struct Theme
{
    juce::String name;
    juce::Colour background, panel, panelHeader, grid, gridAlt, line, barLine,
                 arp, chord, record, text, textDim, control;
    juce::Colour melody {}, bass {}, counter {}, drums {};   // derived from arp / chord / record in getThemes()
};

const std::vector<Theme>& getThemes();

class ChordpeggioLookAndFeel : public juce::LookAndFeel_V4
{
public:
    ChordpeggioLookAndFeel();
    void setTheme (const Theme& t);
    const Theme& getTheme() const { return theme; }

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float start, float end, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool over, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int h) override;
    juce::Font getLabelFont (juce::Label&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float min, float max,
                           juce::Slider::SliderStyle, juce::Slider&) override;

private:
    Theme theme;
};
