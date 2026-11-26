// Dungeon Rogue - scale-locked piano-roll grid for one track.
#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

struct EditSettings
{
    enum Tool { Draw, Paint, Select, Erase };
    Tool tool = Draw;
    double grid = 0.5;          // beats
    bool snap = true;
    bool scaleLock = true;
    bool chordMode = false;
    int chordType = 0;
    bool assist = false;
    std::string assistPreset;
    bool inputQuantize = true;
    double defaultLength = 1.0;
};

class PianoRoll : public juce::Component
{
public:
    PianoRoll (DungeonRogueProcessor& p, EditSettings& s, int trackIndex);
    void setTrackIndex (int i) { trackIndex = i; repaint(); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool keyPressed (const juce::KeyPress&) override;
    void fitToNotes();
    void deleteSelected();
    void selectAllNotes();

    std::function<void (float)> onResizeRequest;   // mouse-wheel grows/shrinks the track
    std::function<void()> onFocused;

private:
    dr::Track* track();
    std::vector<int> rows() const;               // pitches from top to bottom
    juce::Rectangle<float> gridArea() const;
    float beatToX (double b) const;
    double xToBeat (float x) const;
    int yToPitch (float y) const;
    float pitchToY (int p) const;
    float rowHeight() const;
    double snapBeat (double b) const;
    int hitNote (juce::Point<float> p, bool& onEdge) const;
    void addNoteAt (double beat, int pitch, double len);
    void ensureEditable();

    DungeonRogueProcessor& proc;
    EditSettings& settings;
    int trackIndex;
    int viewLow = 48, viewHigh = 84;
    double zoomX = 1.0, scrollX = 0.0;
    bool userScrolled = false;

    enum Drag { None, Create, Move, Resize, PaintDrag, EraseDrag, Rubber, Velocity } drag = None;
    int dragNote = -1;
    juce::Point<float> dragStart;
    std::vector<dr::Note> dragOrig;
    double paintLastBeat = -1;
    juce::Rectangle<float> rubber;
    bool editOpen = false;
    bool gateMode = false;   // lane under the notes shows GATE instead of VEL
    static constexpr int keyW = 34, chordH = 16, velH = 26;
};
