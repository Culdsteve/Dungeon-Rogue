// Dungeon Rogue - export dialogs: MIDI, WAV and MP3 for loops and patterns.
#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

namespace drexport
{
void exportLoopMidi (const dr::Loop& loop);
void exportLoopAudio (DungeonRogueProcessor& proc, const dr::Loop& loop);
void exportPatternMidi (const dr::Pattern& p);
void exportPatternAudio (const dr::Pattern& p);
void chooseFile (const juce::String& title, const juce::File& initial, const juce::String& pattern, bool save, std::function<void (juce::File)> cb);
std::vector<std::pair<dr::Loop, int>> patternBlocks (const dr::Pattern& p);
}
