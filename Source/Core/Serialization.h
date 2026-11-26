// Dungeon Rogue - JSON (de)serialization, undo history and pattern helpers.
#pragma once
#include "Model.h"
#include <string>
#include <vector>
#include <cstdint>

namespace dr
{
std::string loopToJson (const Loop& loop, bool pretty = true);
bool loopFromJson (const std::string& json, Loop& out);
std::string patchToJson (const SynthPatch& p);
bool patchFromJson (const std::string& json, SynthPatch& out);
std::string patternToJson (const Pattern& p);
bool patternFromJson (const std::string& json, Pattern& out);

bool writeTextFile (const std::string& path, const std::string& text);
bool readTextFile (const std::string& path, std::string& text);

/** Snapshot-based undo/redo of whole loops. */
class History
{
public:
    void push (const Loop& before);
    bool canUndo() const { return ! undoStack.empty(); }
    bool canRedo() const { return ! redoStack.empty(); }
    bool undo (Loop& current);
    bool redo (Loop& current);
    void clear() { undoStack.clear(); redoStack.clear(); }
private:
    std::vector<std::string> undoStack, redoStack;
    static constexpr size_t maxDepth = 200;
};

namespace pattern
{
    /** Transposes/maps a loop into the given key and scale. */
    Loop conform (const Loop& src, int key, int scale);
    /** Builds a pattern from a library of loops (random order, intro/outro shape), conformed to key/scale. */
    Pattern build (const std::vector<Loop>& library, int key, int scale, uint32_t seed, int blocks = 6);
    /** Replaces block loops with random compatible loops, keeping the structure. */
    void randomizeLoops (Pattern& p, const std::vector<Loop>& library, int key, int scale, uint32_t seed);
    double lengthSeconds (const Pattern& p);
}
} // namespace dr
