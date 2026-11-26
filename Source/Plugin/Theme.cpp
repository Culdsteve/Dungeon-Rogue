#include "Theme.h"

namespace drui
{
using juce::Colour;

const std::vector<Theme>& themes()
{
    static const std::vector<Theme> t = {
        // Default: white with yellow highlights against teal
        { "Dungeon Teal", Colour (0xff0e5a5f), Colour (0xff13706f), Colour (0xff0b4a4f), Colour (0xffffffff), Colour (0xffbfe3df),
          Colour (0xffffd23f), Colour (0xffc9a227), Colour (0x22ffffff), Colour (0x55ffffff), Colour (0xffffd23f), Colour (0xffffffff),
          Colour (0xffff5d5d), Colour (0xffeaf6f4), Colour (0xff0b3f43) },
        { "Crypt", Colour (0xff17141c), Colour (0xff241f2d), Colour (0xff100e14), Colour (0xffe9e4f0), Colour (0xff9d93ad),
          Colour (0xffb48cff), Colour (0xff7f5fc0), Colour (0x18ffffff), Colour (0x40ffffff), Colour (0xffb48cff), Colour (0xfff1e8ff),
          Colour (0xffff5577), Colour (0xffcfc8d8), Colour (0xff1a1720) },
        { "Parchment", Colour (0xffe9dcbf), Colour (0xfff3e8cf), Colour (0xffd9c8a3), Colour (0xff3b2a17), Colour (0xff7a6448),
          Colour (0xffa0521d), Colour (0xff7a3d14), Colour (0x223b2a17), Colour (0x553b2a17), Colour (0xffa0521d), Colour (0xff3b2a17),
          Colour (0xffb3261e), Colour (0xfffff8e8), Colour (0xff5a4630) },
        { "Frost", Colour (0xffdbe9f5), Colour (0xffeef5fb), Colour (0xffc5d9ea), Colour (0xff10273d), Colour (0xff4f6b86),
          Colour (0xff2f8fd8), Colour (0xff1f6aa5), Colour (0x2210273d), Colour (0x5510273d), Colour (0xff2f8fd8), Colour (0xff0b1d2e),
          Colour (0xffd8344a), Colour (0xffffffff), Colour (0xff6c87a3) },
        { "Torchlight", Colour (0xff0d0b09), Colour (0xff1c1712), Colour (0xff070605), Colour (0xfff7e9d6), Colour (0xffb39d80),
          Colour (0xffff8a1f), Colour (0xffc1621a), Colour (0x18ffffff), Colour (0x40ffffff), Colour (0xffff8a1f), Colour (0xfffff1dc),
          Colour (0xffff4433), Colour (0xffd9cbb8), Colour (0xff1c1712) },
    };
    return t;
}

static int currentTheme = 0;
const Theme& theme() { return themes()[(size_t) juce::jlimit (0, (int) themes().size() - 1, currentTheme)]; }
void setTheme (int i) { currentTheme = juce::jlimit (0, (int) themes().size() - 1, i); }
int themeIndex() { return currentTheme; }

//==============================================================================
LookAndFeel::LookAndFeel() { applyTheme(); }

void LookAndFeel::applyTheme()
{
    auto& t = theme();
    setColour (juce::ResizableWindow::backgroundColourId, t.bg);
    setColour (juce::TextButton::buttonColourId, t.panelAlt);
    setColour (juce::TextButton::buttonOnColourId, t.accent);
    setColour (juce::TextButton::textColourOffId, t.text);
    setColour (juce::TextButton::textColourOnId, t.panelAlt);
    setColour (juce::ComboBox::backgroundColourId, t.panelAlt);
    setColour (juce::ComboBox::textColourId, t.text);
    setColour (juce::ComboBox::outlineColourId, t.grid);
    setColour (juce::ComboBox::arrowColourId, t.accent);
    setColour (juce::PopupMenu::backgroundColourId, t.panelAlt);
    setColour (juce::PopupMenu::textColourId, t.text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, t.accent);
    setColour (juce::PopupMenu::highlightedTextColourId, t.panelAlt);
    setColour (juce::PopupMenu::headerTextColourId, t.accent);
    setColour (juce::Label::textColourId, t.text);
    setColour (juce::Slider::thumbColourId, t.accent);
    setColour (juce::Slider::trackColourId, t.accentDim);
    setColour (juce::Slider::rotarySliderFillColourId, t.accent);
    setColour (juce::Slider::rotarySliderOutlineColourId, t.panelAlt);
    setColour (juce::Slider::textBoxTextColourId, t.text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, t.panelAlt);
    setColour (juce::TextEditor::backgroundColourId, t.panelAlt);
    setColour (juce::TextEditor::textColourId, t.text);
    setColour (juce::TextEditor::outlineColourId, t.grid);
    setColour (juce::TextEditor::focusedOutlineColourId, t.accent);
    setColour (juce::TextEditor::highlightColourId, t.accentDim);
    setColour (juce::CaretComponent::caretColourId, t.accent);
    setColour (juce::ListBox::backgroundColourId, t.panelAlt);
    setColour (juce::ListBox::textColourId, t.text);
    setColour (juce::ScrollBar::thumbColourId, t.accentDim);
    setColour (juce::ToggleButton::textColourId, t.text);
    setColour (juce::ToggleButton::tickColourId, t.accent);
    setColour (juce::ToggleButton::tickDisabledColourId, t.textDim);
    setColour (juce::TooltipWindow::backgroundColourId, t.panelAlt.darker (0.2f));
    setColour (juce::TooltipWindow::textColourId, t.text);
    setColour (juce::TooltipWindow::outlineColourId, t.accent);
    setColour (juce::AlertWindow::backgroundColourId, t.panel);
    setColour (juce::AlertWindow::textColourId, t.text);
    setColour (juce::AlertWindow::outlineColourId, t.accent);
    setColour (juce::TabbedButtonBar::tabOutlineColourId, t.grid);
    setColour (juce::TabbedComponent::backgroundColourId, t.bg);
    setColour (juce::TabbedComponent::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::MidiKeyboardComponent::whiteNoteColourId, t.keyWhite);
    setColour (juce::MidiKeyboardComponent::blackNoteColourId, t.keyBlack);
    setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, t.accent);
    setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, t.accent.withAlpha (0.4f));
    setColour (juce::ProgressBar::foregroundColourId, t.accent);
    setColour (juce::ProgressBar::backgroundColourId, t.panelAlt);
    getCurrentColourScheme().setUIColour (ColourScheme::windowBackground, t.panel);
    getCurrentColourScheme().setUIColour (ColourScheme::widgetBackground, t.panelAlt);
    getCurrentColourScheme().setUIColour (ColourScheme::menuBackground, t.panelAlt);
    getCurrentColourScheme().setUIColour (ColourScheme::outline, t.grid);
    getCurrentColourScheme().setUIColour (ColourScheme::defaultText, t.text);
    getCurrentColourScheme().setUIColour (ColourScheme::highlightedFill, t.accent);
    getCurrentColourScheme().setUIColour (ColourScheme::highlightedText, t.panelAlt);
    getCurrentColourScheme().setUIColour (ColourScheme::menuText, t.text);
}

void LookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    auto& t = theme();
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    auto c = b.getToggleState() ? t.accent : t.panelAlt;
    if (! b.isEnabled()) c = c.withAlpha (0.4f);
    if (down) c = c.darker (0.2f);
    else if (over) c = c.brighter (0.12f);
    g.setColour (c);
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (b.getToggleState() ? t.accent.brighter (0.3f) : t.grid.withAlpha (0.6f));
    g.drawRoundedRectangle (r, 5.0f, 1.0f);
}

void LookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    auto& t = theme();
    g.setFont (getTextButtonFont (b, b.getHeight()));
    g.setColour (b.getToggleState() ? t.panelAlt : t.text);
    if (! b.isEnabled()) g.setColour (t.textDim);
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (4, 1), juce::Justification::centred, 2);
}

juce::Font LookAndFeel::getTextButtonFont (juce::TextButton&, int h)
{
    return juce::Font (juce::FontOptions (juce::jmin (15.0f, h * 0.55f), juce::Font::bold));
}

juce::Font LookAndFeel::getComboBoxFont (juce::ComboBox& c)
{
    return juce::Font (juce::FontOptions (juce::jmin (14.0f, c.getHeight() * 0.55f)));
}

void LookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& c)
{
    auto& t = theme();
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (t.panelAlt);
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (c.hasKeyboardFocus (true) ? t.accent : t.grid.withAlpha (0.7f));
    g.drawRoundedRectangle (r, 5.0f, 1.0f);
    juce::Path p;
    const float ax = (float) w - 14.0f, ay = (float) h * 0.5f;
    p.addTriangle (ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3);
    g.setColour (t.accent);
    g.fillPath (p);
}

void LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&)
{
    auto& t = theme();
    auto r = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (3.0f);
    const float size = juce::jmin (r.getWidth(), r.getHeight());
    r = r.withSizeKeepingCentre (size, size);
    const float cx = r.getCentreX(), cy = r.getCentreY(), rad = size * 0.5f;
    g.setColour (t.panelAlt);
    g.fillEllipse (r);
    juce::Path track;
    track.addCentredArc (cx, cy, rad - 2, rad - 2, 0, start, end, true);
    g.setColour (t.grid.withAlpha (0.8f));
    g.strokePath (track, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    juce::Path val;
    const float angle = start + pos * (end - start);
    val.addCentredArc (cx, cy, rad - 2, rad - 2, 0, start, angle, true);
    g.setColour (t.accent);
    g.strokePath (val, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    juce::Path ptr;
    ptr.addRoundedRectangle (-1.5f, -rad + 5, 3.0f, rad * 0.5f, 1.5f);
    g.setColour (t.text);
    g.fillPath (ptr, juce::AffineTransform::rotation (angle).translated (cx, cy));
}

void LookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float minPos, float maxPos, juce::Slider::SliderStyle style, juce::Slider& s)
{
    if (style != juce::Slider::LinearHorizontal && style != juce::Slider::LinearVertical)
    {
        LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, pos, minPos, maxPos, style, s);
        return;
    }
    auto& t = theme();
    const bool horiz = style == juce::Slider::LinearHorizontal;
    auto r = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
    juce::Rectangle<float> trackR = horiz ? r.withSizeKeepingCentre (r.getWidth(), 4.0f) : r.withSizeKeepingCentre (4.0f, r.getHeight());
    g.setColour (t.panelAlt.darker (0.2f));
    g.fillRoundedRectangle (trackR, 2.0f);
    g.setColour (t.accent);
    if (horiz) g.fillRoundedRectangle (trackR.withRight (pos), 2.0f);
    else g.fillRoundedRectangle (trackR.withTop (pos), 2.0f);
    auto thumb = horiz ? juce::Rectangle<float> (pos - 5, r.getCentreY() - 7, 10, 14) : juce::Rectangle<float> (r.getCentreX() - 7, pos - 5, 14, 10);
    g.setColour (t.text);
    g.fillRoundedRectangle (thumb, 3.0f);
}

void LookAndFeel::drawTabButton (juce::TabBarButton& b, juce::Graphics& g, bool over, bool)
{
    auto& t = theme();
    auto r = b.getLocalBounds().toFloat().reduced (2.0f, 3.0f);
    const bool active = b.isFrontTab();
    g.setColour (active ? t.accent : (over ? t.panel.brighter (0.1f) : t.panelAlt));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (active ? t.panelAlt : t.text);
    g.setFont (juce::Font (juce::FontOptions (15.0f, juce::Font::bold)));
    g.drawText (b.getButtonText().toUpperCase(), r, juce::Justification::centred);
}

void LookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool)
{
    auto& t = theme();
    auto r = b.getLocalBounds().toFloat();
    auto box = r.removeFromLeft (r.getHeight()).reduced (4.0f);
    g.setColour (b.getToggleState() ? t.accent : t.panelAlt);
    g.fillRoundedRectangle (box, 3.0f);
    g.setColour (over ? t.accent : t.grid);
    g.drawRoundedRectangle (box, 3.0f, 1.0f);
    if (b.getToggleState())
    {
        juce::Path tick;
        tick.startNewSubPath (box.getX() + box.getWidth() * 0.22f, box.getCentreY());
        tick.lineTo (box.getX() + box.getWidth() * 0.42f, box.getBottom() - box.getHeight() * 0.25f);
        tick.lineTo (box.getRight() - box.getWidth() * 0.2f, box.getY() + box.getHeight() * 0.25f);
        g.setColour (t.panelAlt);
        g.strokePath (tick, juce::PathStrokeType (2.0f));
    }
    g.setColour (t.text);
    g.setFont (juce::Font (juce::FontOptions (13.0f)));
    g.drawText (b.getButtonText(), r.withTrimmedLeft (2), juce::Justification::centredLeft);
}

//==============================================================================
namespace icons
{
void draw (juce::Graphics& g, Type type, juce::Rectangle<float> r, juce::Colour c, int pips)
{
    const float s = juce::jmin (r.getWidth(), r.getHeight());
    r = r.withSizeKeepingCentre (s, s);
    g.setColour (c);
    juce::Path p;
    const float x = r.getX(), y = r.getY();
    auto P = [&] (float fx, float fy) { return juce::Point<float> (x + fx * s, y + fy * s); };
    const float stroke = juce::jmax (1.5f, s * 0.09f);
    switch (type)
    {
        case Dice:
        {
            auto box = r.reduced (s * 0.08f);
            g.drawRoundedRectangle (box, s * 0.18f, stroke);
            const float d = s * 0.14f;
            auto pip = [&] (float fx, float fy) { g.fillEllipse (box.getX() + fx * box.getWidth() - d * 0.5f, box.getY() + fy * box.getHeight() - d * 0.5f, d, d); };
            const float a = 0.28f, b = 0.72f, m = 0.5f;
            if (pips % 2 == 1) pip (m, m);
            if (pips >= 2) { pip (a, a); pip (b, b); }
            if (pips >= 4) { pip (b, a); pip (a, b); }
            if (pips == 6) { pip (a, m); pip (b, m); }
            break;
        }
        case Play:
            p.addTriangle (P (0.25f, 0.15f), P (0.25f, 0.85f), P (0.85f, 0.5f));
            g.fillPath (p); break;
        case Stop:
            g.fillRoundedRectangle (r.reduced (s * 0.2f), s * 0.06f); break;
        case Record:
            g.fillEllipse (r.reduced (s * 0.22f)); break;
        case Note:
        {
            g.fillEllipse (x + s * 0.18f, y + s * 0.6f, s * 0.32f, s * 0.24f);
            g.fillRect (x + s * 0.44f, y + s * 0.15f, stroke, s * 0.58f);
            p.startNewSubPath (P (0.46f, 0.15f));
            p.quadraticTo (P (0.62f, 0.2f), P (0.78f, 0.42f));
            g.strokePath (p, juce::PathStrokeType (stroke * 1.2f));
            break;
        }
        case Undo:
        case Redo:
        {
            const bool redo = type == Redo;
            p.addCentredArc (x + s * 0.5f, y + s * 0.55f, s * 0.28f, s * 0.26f, 0, redo ? -2.2f : 2.2f, 0.0f, true);
            g.strokePath (p, juce::PathStrokeType (stroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            juce::Path a;
            const float ax = redo ? 0.78f : 0.22f;
            a.addTriangle (P (ax - 0.13f, 0.38f), P (ax + 0.13f, 0.38f), P (ax, 0.6f));
            g.fillPath (a.createPathWithRoundedCorners (1.0f), juce::AffineTransform::rotation (redo ? -0.5f : 0.5f, x + ax * s, y + 0.45f * s));
            break;
        }
        case Maximize:
            g.drawRect (r.reduced (s * 0.2f), stroke);
            g.fillRect (r.reduced (s * 0.2f).removeFromTop (s * 0.14f));
            break;
        case Drag:
            for (int i = 0; i < 3; ++i)
                for (int j = 0; j < 2; ++j)
                    g.fillEllipse (x + s * (0.32f + 0.26f * j), y + s * (0.2f + 0.26f * i), s * 0.14f, s * 0.14f);
            break;
        case Lock:
            g.fillRoundedRectangle (x + s * 0.22f, y + s * 0.45f, s * 0.56f, s * 0.42f, s * 0.06f);
            p.addCentredArc (x + s * 0.5f, y + s * 0.45f, s * 0.17f, s * 0.2f, 0, -1.57f, 1.57f, true);
            g.strokePath (p, juce::PathStrokeType (stroke));
            break;
        case Panic:
            p.addTriangle (P (0.5f, 0.1f), P (0.92f, 0.85f), P (0.08f, 0.85f));
            g.strokePath (p.createPathWithRoundedCorners (2.0f), juce::PathStrokeType (stroke));
            g.fillRect (x + s * 0.46f, y + s * 0.35f, s * 0.08f, s * 0.28f);
            g.fillEllipse (x + s * 0.455f, y + s * 0.68f, s * 0.09f, s * 0.09f);
            break;
        case Sync:
            p.addCentredArc (x + s * 0.5f, y + s * 0.5f, s * 0.3f, s * 0.3f, 0, 0.4f, 2.8f, true);
            p.addCentredArc (x + s * 0.5f, y + s * 0.5f, s * 0.3f, s * 0.3f, 0, 3.54f, 5.94f, true);
            g.strokePath (p, juce::PathStrokeType (stroke));
            {
                juce::Path a;
                a.addTriangle (P (0.68f, 0.82f), P (0.9f, 0.7f), P (0.66f, 0.62f));
                a.addTriangle (P (0.32f, 0.18f), P (0.1f, 0.3f), P (0.34f, 0.38f));
                g.fillPath (a);
            }
            break;
        case Plus:
            g.fillRect (x + s * 0.45f, y + s * 0.18f, s * 0.1f, s * 0.64f);
            g.fillRect (x + s * 0.18f, y + s * 0.45f, s * 0.64f, s * 0.1f);
            break;
        case Close:
            p.startNewSubPath (P (0.25f, 0.25f)); p.lineTo (P (0.75f, 0.75f));
            p.startNewSubPath (P (0.75f, 0.25f)); p.lineTo (P (0.25f, 0.75f));
            g.strokePath (p, juce::PathStrokeType (stroke));
            break;
        case Palette:
            g.drawEllipse (r.reduced (s * 0.15f), stroke);
            for (int i = 0; i < 4; ++i)
            {
                const float ang = -2.4f + i * 0.9f;
                g.fillEllipse (x + s * (0.5f + 0.2f * std::cos (ang)) - s * 0.06f, y + s * (0.5f + 0.2f * std::sin (ang)) - s * 0.06f, s * 0.12f, s * 0.12f);
            }
            break;
        case Save:
            g.drawRoundedRectangle (r.reduced (s * 0.18f), 2.0f, stroke);
            g.fillRect (x + s * 0.32f, y + s * 0.18f, s * 0.36f, s * 0.2f);
            g.fillRect (x + s * 0.3f, y + s * 0.55f, s * 0.4f, s * 0.27f);
            break;
        case Open:
            p.startNewSubPath (P (0.15f, 0.8f)); p.lineTo (P (0.15f, 0.25f)); p.lineTo (P (0.4f, 0.25f)); p.lineTo (P (0.48f, 0.33f));
            p.lineTo (P (0.85f, 0.33f)); p.lineTo (P (0.85f, 0.8f)); p.closeSubPath();
            g.strokePath (p, juce::PathStrokeType (stroke));
            break;
        case Export:
            g.fillRect (x + s * 0.45f, y + s * 0.15f, s * 0.1f, s * 0.45f);
            p.addTriangle (P (0.3f, 0.5f), P (0.7f, 0.5f), P (0.5f, 0.7f));
            g.fillPath (p);
            g.fillRect (x + s * 0.18f, y + s * 0.78f, s * 0.64f, s * 0.08f);
            break;
        case Help:
            g.drawEllipse (r.reduced (s * 0.12f), stroke);
            g.setFont (juce::Font (juce::FontOptions (s * 0.6f, juce::Font::bold)));
            g.drawText ("?", r, juce::Justification::centred);
            break;
        case Up:
            p.addTriangle (P (0.2f, 0.68f), P (0.8f, 0.68f), P (0.5f, 0.28f));
            g.fillPath (p); break;
        case Down:
            p.addTriangle (P (0.2f, 0.32f), P (0.8f, 0.32f), P (0.5f, 0.72f));
            g.fillPath (p); break;
        case Gate:
        {
            // dungeon portcullis: stone arch with iron bars
            juce::Path arch;
            const float gx = x + s * 0.12f, gw = s * 0.76f, gy = y + s * 0.1f, gh = s * 0.82f;
            arch.startNewSubPath (gx, gy + gh);
            arch.lineTo (gx, gy + gw * 0.5f);
            arch.addCentredArc (gx + gw * 0.5f, gy + gw * 0.5f, gw * 0.5f, gw * 0.5f, 0, -1.5708f, 1.5708f);
            arch.lineTo (gx + gw, gy + gh);
            g.strokePath (arch, juce::PathStrokeType (stroke * 1.4f, juce::PathStrokeType::mitered, juce::PathStrokeType::square));
            for (int i = 1; i <= 3; ++i)
            {
                const float bx = gx + gw * i / 4.0f;
                const float topY = gy + gw * 0.5f - std::sqrt (std::max (0.0f, (gw * 0.5f) * (gw * 0.5f) - (bx - gx - gw * 0.5f) * (bx - gx - gw * 0.5f)));
                g.fillRect (bx - stroke * 0.45f, topY, stroke * 0.9f, gy + gh * 0.86f - topY);
                juce::Path spike;
                spike.addTriangle (bx - stroke, gy + gh * 0.86f, bx + stroke, gy + gh * 0.86f, bx, gy + gh * 0.96f);
                g.fillPath (spike);
            }
            for (float fy : { 0.55f, 0.75f })
                g.fillRect (gx + stroke, gy + gh * fy, gw - stroke * 2, stroke * 0.8f);
            break;
        }
        case Chord:
            for (int i = 0; i < 3; ++i) g.fillEllipse (x + s * (0.3f + 0.06f * (i % 2)), y + s * (0.62f - 0.2f * i), s * 0.3f, s * 0.2f);
            g.fillRect (x + s * 0.58f, y + s * 0.12f, stroke, s * 0.6f);
            break;
        case Trash:
            g.drawRect (x + s * 0.28f, y + s * 0.32f, s * 0.44f, s * 0.52f, stroke);
            g.fillRect (x + s * 0.2f, y + s * 0.22f, s * 0.6f, stroke);
            g.fillRect (x + s * 0.42f, y + s * 0.14f, s * 0.16f, stroke);
            for (float lx : { 0.42f, 0.58f }) g.fillRect (x + s * lx - stroke * 0.3f, y + s * 0.42f, stroke * 0.6f, s * 0.34f);
            break;
        case Metronome:
            p.addTriangle (P (0.3f, 0.88f), P (0.7f, 0.88f), P (0.5f, 0.12f));
            g.strokePath (p, juce::PathStrokeType (stroke));
            p.clear(); p.startNewSubPath (P (0.5f, 0.7f)); p.lineTo (P (0.72f, 0.3f));
            g.strokePath (p, juce::PathStrokeType (stroke));
            break;
        default: break;
    }
}
} // namespace icons

IconButton::IconButton (icons::Type t, const juce::String& tip, bool toggle) : juce::Button (tip), icon (t)
{
    setTooltip (tip);
    setClickingTogglesState (toggle);
}

void IconButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    auto& t = theme();
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    auto bg = getToggleState() ? t.accent : t.panelAlt;
    if (down) bg = bg.darker (0.2f); else if (over) bg = bg.brighter (0.15f);
    if (! isEnabled()) bg = bg.withAlpha (0.4f);
    g.setColour (bg);
    g.fillRoundedRectangle (r, juce::jmin (8.0f, r.getHeight() * 0.25f));
    g.setColour (over ? t.accent : t.grid.withAlpha (0.6f));
    g.drawRoundedRectangle (r, juce::jmin (8.0f, r.getHeight() * 0.25f), 1.0f);
    auto fg = getToggleState() ? t.panelAlt : (icon == icons::Record ? t.danger : t.text);
    if (! isEnabled()) fg = fg.withAlpha (0.4f);
    auto ir = r.reduced (r.getHeight() * 0.16f);
    if (label.isNotEmpty())
    {
        auto lr = ir.removeFromRight (ir.getWidth() - ir.getHeight() - 2);
        g.setColour (fg);
        g.setFont (juce::Font (juce::FontOptions (juce::jmin (15.0f, r.getHeight() * 0.42f), juce::Font::bold)));
        g.drawFittedText (label, lr.toNearestInt(), juce::Justification::centredLeft, 1);
    }
    icons::draw (g, icon, ir, fg, pips);
}

//==============================================================================
Knob::Knob (const juce::String& l, double min, double max, double def, const juce::String& suffix) : label (l)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setRange (min, max, 0.0);
    slider.setValue (def, juce::dontSendNotification);
    slider.setDoubleClickReturnValue (true, def);
    slider.setPopupDisplayEnabled (true, true, nullptr);
    slider.setTextValueSuffix (suffix);
    slider.onValueChange = [this] { if (onChange) onChange (slider.getValue()); };
    slider.onDragStart = [this] { if (onDragStart) onDragStart(); };
    slider.onDragEnd = [this] { if (onDragEnd) onDragEnd(); };
    slider.setTooltip (l + " (double-click to reset)");
    addAndMakeVisible (slider);
}

void Knob::resized()
{
    auto r = getLocalBounds();
    r.removeFromBottom (14);
    slider.setBounds (r);
}

void Knob::paint (juce::Graphics& g)
{
    g.setColour (theme().textDim);
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.drawText (label.toUpperCase(), getLocalBounds().removeFromBottom (14), juce::Justification::centred);
}

//==============================================================================
juce::File userDataDir()
{
    auto d = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Dungeon Rogue");
    d.createDirectory();
    return d;
}

juce::File userDir (const juce::String& sub)
{
    auto d = userDataDir().getChildFile (sub);
    d.createDirectory();
    return d;
}

juce::PropertiesFile& settings()
{
    static std::unique_ptr<juce::PropertiesFile> p = []
    {
        juce::PropertiesFile::Options o;
        o.applicationName = "DungeonRogue";
        o.filenameSuffix = ".settings";
        o.folderName = "Dungeon Rogue";
        o.osxLibrarySubFolder = "Application Support";
        o.storageFormat = juce::PropertiesFile::storeAsXML;
        return std::make_unique<juce::PropertiesFile> (o);
    }();
    return *p;
}
} // namespace drui
