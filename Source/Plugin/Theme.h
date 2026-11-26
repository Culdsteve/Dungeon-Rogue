// Dungeon Rogue - colour themes, look-and-feel, vector icons and small shared widgets.
#pragma once
#include <JuceHeader.h>

namespace drui
{
struct Theme
{
    juce::String name;
    juce::Colour bg, panel, panelAlt, text, textDim, accent, accentDim, grid, gridStrong, noteFill, noteOutline, danger, keyWhite, keyBlack;
};

const std::vector<Theme>& themes();
const Theme& theme();                 // current theme
void setTheme (int index);
int themeIndex();

class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel();
    void applyTheme();
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int h) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos, juce::Slider::SliderStyle, juce::Slider&) override;
    int getTabButtonBestWidth (juce::TabBarButton&, int) override { return 120; }
    void drawTabButton (juce::TabBarButton&, juce::Graphics&, bool over, bool down) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool over, bool down) override;
};

namespace icons
{
    enum Type { Dice, Play, Stop, Note, Undo, Redo, Maximize, Drag, Lock, Panic, Sync, Plus, Close, Record, Palette, Save, Open, Export, Help, Up, Down, Metronome, Gate, Chord, Trash };
    void draw (juce::Graphics& g, Type t, juce::Rectangle<float> r, juce::Colour c, int pips = 5);
}

/** Small square button drawing a vector icon; optionally a toggle. */
class IconButton : public juce::Button
{
public:
    IconButton (icons::Type t, const juce::String& tooltip, bool toggle = false);
    void setIcon (icons::Type t) { icon = t; repaint(); }
    void setPips (int p) { pips = p; repaint(); }
    void setLabel (const juce::String& s) { label = s; repaint(); }
    void paintButton (juce::Graphics&, bool over, bool down) override;
private:
    icons::Type icon;
    int pips = 5;
    juce::String label;
};

/** Rotary knob with label, double-click reset and value popup. */
class Knob : public juce::Component
{
public:
    Knob (const juce::String& label, double min, double max, double def, const juce::String& suffix = {});
    juce::Slider slider;
    void resized() override;
    void paint (juce::Graphics&) override;
    std::function<void (double)> onChange;
    std::function<void()> onDragStart, onDragEnd;
private:
    juce::String label;
};

juce::File userDataDir();
juce::File userDir (const juce::String& sub);
juce::PropertiesFile& settings();
} // namespace drui
