#include "Theme.h"

using juce::Colour;

const std::vector<Theme>& getThemes()
{
    static const std::vector<Theme> t = [] {
    std::vector<Theme> v = {
        { "Arcane Night", Colour (0xff0f1220), Colour (0xff181c2e), Colour (0xff20253b), Colour (0xff141828), Colour (0xff181d30),
          Colour (0xff262c45), Colour (0xff3d4670), Colour (0xff4fd1c5), Colour (0xffb794f4), Colour (0xfff56565),
          Colour (0xffe2e8f0), Colour (0xff8a93b2), Colour (0xff2a3150) },
        { "Obsidian Rune", Colour (0xff07070c), Colour (0xff111118), Colour (0xff1a1a26), Colour (0xff0b0b12), Colour (0xff10101a),
          Colour (0xff20202e), Colour (0xff3a3a55), Colour (0xff00f5d4), Colour (0xfff15bb5), Colour (0xfffee440),
          Colour (0xfff0f0ff), Colour (0xff8c8cae), Colour (0xff22223a) },
        { "Dragon Dusk", Colour (0xff1e1324), Colour (0xff2a1a30), Colour (0xff35203b), Colour (0xff23162a), Colour (0xff281a2f),
          Colour (0xff3b2541), Colour (0xff5a3760), Colour (0xffff9e64), Colour (0xffff5e7e), Colour (0xffffd166),
          Colour (0xfffbe9f0), Colour (0xffb79ab8), Colour (0xff43284a) },
        { "Elven Forest", Colour (0xff101a14), Colour (0xff17241c), Colour (0xff1e2e24), Colour (0xff132019), Colour (0xff17261e),
          Colour (0xff243a2d), Colour (0xff3b5c47), Colour (0xff8bd450), Colour (0xff4ec9b0), Colour (0xffe9c46a),
          Colour (0xffe6f2e8), Colour (0xff8fa897), Colour (0xff2a4234) },
        { "Sunken Sea", Colour (0xff0a1622), Colour (0xff0f2032), Colour (0xff15293f), Colour (0xff0c1b2a), Colour (0xff102236),
          Colour (0xff1b3350), Colour (0xff2d5480), Colour (0xff48cae4), Colour (0xff90e0ef), Colour (0xffff8fab),
          Colour (0xffe0f4ff), Colour (0xff7fa3c0), Colour (0xff17324f) },
        { "Fairy Court", Colour (0xfffff0f6), Colour (0xffffe3ef), Colour (0xffffd1e4), Colour (0xfffff7fb), Colour (0xffffeef5),
          Colour (0xfff5c6da), Colour (0xffe59bbd), Colour (0xff7b61ff), Colour (0xffff4d94), Colour (0xff00b894),
          Colour (0xff4a2040), Colour (0xff9a6a88), Colour (0xffffc2dc) },
        { "Parchment", Colour (0xfff3e9d2), Colour (0xffeadcbc), Colour (0xffdfcda5), Colour (0xfff8f0dc), Colour (0xffefe2c4),
          Colour (0xffd8c69c), Colour (0xff9c8358), Colour (0xff2f6b57), Colour (0xff8a2323), Colour (0xff23477f),
          Colour (0xff2b1d0e), Colour (0xff7a6446), Colour (0xffd2bf96) },
        { "Forge Ember", Colour (0xff140d0a), Colour (0xff1f1410), Colour (0xff2a1b15), Colour (0xff180f0c), Colour (0xff1d130f),
          Colour (0xff33221a), Colour (0xff5a3a2b), Colour (0xffff7b00), Colour (0xffff3d00), Colour (0xffffd000),
          Colour (0xfffbeee6), Colour (0xffb39282), Colour (0xff3a261d) },
    };
    for (auto& th : v)
    {
        const bool light = th.background.getPerceivedBrightness() > 0.5f;
        th.melody = th.arp.withRotatedHue (-0.16f).withMultipliedSaturation (1.05f);
        th.bass = th.chord.withRotatedHue (-0.12f);
        th.counter = th.chord.interpolatedWith (th.arp, 0.5f).withRotatedHue (0.12f);
        th.drums = th.record.withRotatedHue (-0.08f).withMultipliedSaturation (0.85f);
        if (light) { th.melody = th.melody.darker (0.15f); th.bass = th.bass.darker (0.15f); th.counter = th.counter.darker (0.15f); th.drums = th.drums.darker (0.1f); }
    }
    return v;
    }();
    return t;
}

ChordpeggioLookAndFeel::ChordpeggioLookAndFeel() { setTheme (getThemes().front()); }

void ChordpeggioLookAndFeel::setTheme (const Theme& t)
{
    theme = t;
    using namespace juce;
    setColour (ResizableWindow::backgroundColourId, t.background);
    setColour (Label::textColourId, t.text);
    setColour (TextButton::buttonColourId, t.control);
    setColour (TextButton::buttonOnColourId, t.arp);
    setColour (TextButton::textColourOffId, t.text);
    setColour (TextButton::textColourOnId, t.background);
    setColour (ComboBox::backgroundColourId, t.control);
    setColour (ComboBox::textColourId, t.text);
    setColour (ComboBox::outlineColourId, t.line);
    setColour (ComboBox::arrowColourId, t.textDim);
    setColour (PopupMenu::backgroundColourId, t.panel);
    setColour (PopupMenu::textColourId, t.text);
    setColour (PopupMenu::highlightedBackgroundColourId, t.arp.withAlpha (0.35f));
    setColour (PopupMenu::highlightedTextColourId, t.text);
    setColour (Slider::textBoxTextColourId, t.text);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    setColour (Slider::thumbColourId, t.arp);
    setColour (Slider::trackColourId, t.arp);
    setColour (Slider::backgroundColourId, t.control);
    setColour (ToggleButton::textColourId, t.text);
    setColour (ToggleButton::tickColourId, t.arp);
    setColour (TooltipWindow::backgroundColourId, t.panelHeader);
    setColour (TooltipWindow::textColourId, t.text);
    setColour (TooltipWindow::outlineColourId, t.line);
    setColour (AlertWindow::backgroundColourId, t.panel);
    setColour (AlertWindow::textColourId, t.text);
    setColour (TextEditor::backgroundColourId, t.grid);
    setColour (TextEditor::textColourId, t.text);
    setColour (TextEditor::outlineColourId, t.line);
    setColour (ListBox::backgroundColourId, t.grid);
    setColour (ListBox::textColourId, t.text);
    setColour (DocumentWindow::textColourId, t.text);
    setColour (TableHeaderComponent::backgroundColourId, t.panelHeader);
    setColour (TableHeaderComponent::textColourId, t.text);
    setColour (TableListBox::backgroundColourId, t.grid);
    setColour (ScrollBar::thumbColourId, t.line);
    setColour (MidiKeyboardComponent::keyDownOverlayColourId, t.arp.withAlpha (0.6f));
    setColour (MidiKeyboardComponent::mouseOverKeyOverlayColourId, t.arp.withAlpha (0.25f));
    setColour (MidiKeyboardComponent::shadowColourId, Colours::transparentBlack);
}

void ChordpeggioLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                               float start, float end, juce::Slider& s)
{
    using namespace juce;
    auto accent = s.findColour (Slider::rotarySliderFillColourId);
    if (accent == Colour()) accent = theme.arp;
    auto bounds = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (3.0f);
    float r = jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    auto c = bounds.getCentre();
    float angle = start + pos * (end - start);
    float thick = jmax (2.5f, r * 0.18f);

    Path bg; bg.addCentredArc (c.x, c.y, r - thick, r - thick, 0, start, end, true);
    g.setColour (theme.control.brighter (0.15f));
    g.strokePath (bg, PathStrokeType (thick, PathStrokeType::curved, PathStrokeType::rounded));

    Path val; val.addCentredArc (c.x, c.y, r - thick, r - thick, 0, start, angle, true);
    g.setColour (accent);
    g.strokePath (val, PathStrokeType (thick, PathStrokeType::curved, PathStrokeType::rounded));

    float inner = r - thick * 2.2f;
    g.setColour (theme.panelHeader.brighter (0.08f));
    g.fillEllipse (c.x - inner, c.y - inner, inner * 2, inner * 2);
    Point<float> tip (c.x + std::sin (angle) * inner * 0.85f, c.y - std::cos (angle) * inner * 0.85f);
    g.setColour (theme.text);
    g.drawLine ({ c, tip }, jmax (1.5f, thick * 0.6f));
}

void ChordpeggioLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float,
                                               float, juce::Slider::SliderStyle style, juce::Slider& s)
{
    if (style != juce::Slider::LinearHorizontal) { LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, pos, 0, 0, style, s); return; }
    auto accent = s.findColour (juce::Slider::trackColourId);
    float cy = y + h * 0.5f;
    g.setColour (theme.control.brighter (0.1f));
    g.fillRoundedRectangle ((float) x, cy - 3, (float) w, 6, 3);
    g.setColour (accent);
    g.fillRoundedRectangle ((float) x, cy - 3, pos - x, 6, 3);
    g.setColour (theme.text);
    g.fillEllipse (pos - 6, cy - 6, 12, 12);
}

void ChordpeggioLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& base,
                                                   bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    auto c = b.getToggleState() ? b.findColour (juce::TextButton::buttonOnColourId) : base;
    if (down) c = c.darker (0.2f); else if (over) c = c.brighter (0.12f);
    g.setColour (c);
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (theme.line);
    g.drawRoundedRectangle (r, 5.0f, 1.0f);
}

void ChordpeggioLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    bool on = b.getToggleState();
    auto accent = b.findColour (juce::ToggleButton::tickColourId);
    g.setColour (on ? accent : theme.control.brighter (over ? 0.1f : 0.0f));
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (on ? accent.brighter (0.3f) : theme.line);
    g.drawRoundedRectangle (r, 5.0f, 1.0f);
    g.setColour (on ? (accent.getPerceivedBrightness() > 0.55f ? juce::Colours::black : juce::Colours::white) : theme.text);
    g.setFont (juce::Font (juce::FontOptions (juce::jmin (14.0f, r.getHeight() * 0.55f), juce::Font::bold)));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (3, 0), juce::Justification::centred, 1);
}

void ChordpeggioLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& cb)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (1.0f);
    g.setColour (cb.findColour (juce::ComboBox::backgroundColourId));
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (theme.line);
    g.drawRoundedRectangle (r, 5.0f, 1.0f);
    juce::Path arrow;
    float ax = w - 14.0f, ay = h * 0.5f;
    arrow.addTriangle (ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3);
    g.setColour (theme.textDim);
    g.fillPath (arrow);
}

juce::Font ChordpeggioLookAndFeel::getComboBoxFont (juce::ComboBox& cb)
{
    return juce::Font (juce::FontOptions (juce::jmin (14.0f, cb.getHeight() * 0.55f)));
}

juce::Font ChordpeggioLookAndFeel::getTextButtonFont (juce::TextButton&, int h)
{
    return juce::Font (juce::FontOptions (juce::jmin (14.0f, h * 0.55f), juce::Font::bold));
}

juce::Font ChordpeggioLookAndFeel::getLabelFont (juce::Label& l)
{
    return juce::Font (juce::FontOptions (juce::jmin (13.0f, juce::jmax (9.0f, l.getHeight() * 0.8f))));
}
