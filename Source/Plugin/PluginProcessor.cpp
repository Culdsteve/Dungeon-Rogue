#include <map>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Theme.h"
#include <cmath>
#include <algorithm>

using namespace dr;

DungeonRogueProcessor::DungeonRogueProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    formatManager.addDefaultFormats();
    for (auto& c : learnCC) c = -1;
    loadKnownPlugins();
    for (int a = 0; a < NumLearnActions; ++a)
        learnCC[(size_t) a] = drui::settings().getIntValue ("learnCC" + juce::String (a), -1);
    trash.reserve (64);
    loop = gen::newLoop ("Crypt", (uint32_t) juce::Random::getSystemRandom().nextInt (1 << 30), 0.5f);
    syncSlots();
    publishSnapshot();
}

DungeonRogueProcessor::~DungeonRogueProcessor()
{
    const juce::ScopedLock sl (slotLock);
    slots.clear();
    patternSlots.clear();
}

const char* DungeonRogueProcessor::learnActionName (int a)
{
    static const char* n[] = { "Play / Stop", "Big Dice", "Speed Knob", "Range Knob", "Density Knob", "Strum Knob", "MIDI Panic" };
    return n[juce::jlimit (0, (int) NumLearnActions - 1, a)];
}

//==============================================================================
void DungeonRogueProcessor::prepareToPlay (double sr, int bs)
{
    sampleRateHz = sr > 0 ? sr : 44100.0;
    blockSize = juce::jmax (32, bs);
    outMidi.ensureSize (4096);
    const juce::ScopedLock sl (slotLock);
    for (auto* set : { &slots, &patternSlots })
        for (auto& s : *set)
        {
            s->synth.prepare (sampleRateHz);
            s->synth.setPatch (s->synth.patch());
            s->buffer.setSize (2, blockSize);
            s->midi.ensureSize (2048);
            s->strip.prepare (sampleRateHz, blockSize);
            if (s->plugin) s->plugin->prepareToPlay (sampleRateHz, blockSize);
        }
    masterBus.prepare (sampleRateHz, blockSize);
    live = LiveEngine();
}

void DungeonRogueProcessor::releaseResources()
{
    const juce::ScopedLock sl (slotLock);
    for (auto& s : slots) if (s->plugin) s->plugin->releaseResources();
}

bool DungeonRogueProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

//==============================================================================
void DungeonRogueProcessor::beginEdit()
{
    history.push (loop);
}

void DungeonRogueProcessor::endEdit()
{
    syncSlots();
    publishSnapshot();
    sendChangeMessage();
}

void DungeonRogueProcessor::refreshPlayback()
{
    publishSnapshot();
    sendChangeMessage();
}

void DungeonRogueProcessor::setLoop (const Loop& l, bool undoable)
{
    if (undoable) beginEdit();
    loop = l;
    activeTrack = juce::jlimit (0, juce::jmax (0, (int) loop.tracks.size() - 1), activeTrack.load());
    endEdit();
}

void DungeonRogueProcessor::undo()
{
    if (history.undo (loop)) endEdit();
}

void DungeonRogueProcessor::redo()
{
    if (history.redo (loop)) endEdit();
}

std::vector<int> DungeonRogueProcessor::targetTracks() const
{
    std::vector<int> r;
    for (int i = 0; i < (int) loop.tracks.size(); ++i)
        if (selectAll || loop.tracks[(size_t) i].selected) r.push_back (i);
    if (r.empty() && ! loop.tracks.empty()) r.push_back (juce::jlimit (0, (int) loop.tracks.size() - 1, activeTrack.load()));
    return r;
}

void DungeonRogueProcessor::addTrack (Role r)
{
    beginEdit();
    Track t = gen::makeTrack (r, loop.mood);
    for (auto& x : loop.tracks) x.selected = false;
    t.selected = true;
    gen::randomPresetForTrack (loop, t, (uint32_t) juce::Random::getSystemRandom().nextInt());
    loop.tracks.push_back (t);
    activeTrack = (int) loop.tracks.size() - 1;
    endEdit();
}

void DungeonRogueProcessor::removeTrack (int index)
{
    if (index < 0 || index >= (int) loop.tracks.size() || loop.tracks.size() <= 1) return;
    captureTrackPluginStates();
    beginEdit();
    loop.tracks.erase (loop.tracks.begin() + index);
    {
        const juce::ScopedLock sl (slotLock);
        if (index < (int) slots.size()) slots.erase (slots.begin() + index);
    }
    activeTrack = juce::jlimit (0, (int) loop.tracks.size() - 1, activeTrack.load());
    endEdit();
}

void DungeonRogueProcessor::setTrackPatch (int index, const SynthPatch& p)
{
    if (index < 0 || index >= (int) loop.tracks.size()) return;
    loop.tracks[(size_t) index].patch = p;
    syncSlots();
    sendChangeMessage();
}

//==============================================================================
std::shared_ptr<DungeonRogueProcessor::Snapshot> DungeonRogueProcessor::buildSnapshot (const Loop& l) const
{
    auto s = std::make_shared<Snapshot>();
    s->lengthBeats = l.lengthBeats();
    s->bpm = l.bpm;
    s->speed = l.speed;
    s->barBeats = l.barBeats();
    s->master = l.master;
    s->key = l.key; s->scale = l.scale;
    for (auto& t : l.tracks)
    {
        TrackPlay tp;
        tp.events = buildEvents (l, t);
        tp.audible = trackAudible (l, t);
        tp.volume = t.volume;
        tp.pan = t.pan;
        tp.mix = t.mix;
        s->tracks.push_back (std::move (tp));
    }
    return s;
}

void DungeonRogueProcessor::publishSnapshot()
{
    auto s = buildSnapshot (loop);
    {
        const juce::SpinLock::ScopedLockType l (snapLock);
        pendingSnap = s;
        trash.clear();
    }
    const juce::ScopedLock cl (cacheLock);
    stateCache = loopToJson (loop, false);
}

void DungeonRogueProcessor::housekeeping()
{
    const juce::SpinLock::ScopedLockType l (snapLock);
    trash.clear();
}

void DungeonRogueProcessor::syncSlots()
{
    const size_t n = loop.tracks.size();
    std::vector<std::unique_ptr<juce::AudioPluginInstance>> newInst (n);
    std::vector<bool> change (n, false);
    {
        // phase 1: create any plugins that the loop wants but the slots don't have (outside the audio lock)
        for (size_t i = 0; i < n; ++i)
        {
            auto& t = loop.tracks[i];
            const juce::String want (t.pluginDesc);
            const juce::String have = i < slots.size() ? slots[i]->desc : juce::String();
            if (want == have) continue;
            change[i] = true;
            if (want.isEmpty()) continue;
            juce::PluginDescription desc;
            if (auto xml = juce::parseXML (want); xml != nullptr && desc.loadFromXml (*xml))
            {
                juce::String err;
                auto inst = formatManager.createPluginInstance (desc, sampleRateHz, blockSize, err);
                if (inst != nullptr)
                {
                    inst->enableAllBuses();
                    inst->prepareToPlay (sampleRateHz, blockSize);
                    if (! t.pluginState.empty())
                    {
                        juce::MemoryBlock mb;
                        if (mb.fromBase64Encoding (t.pluginState)) inst->setStateInformation (mb.getData(), (int) mb.getSize());
                    }
                    newInst[i] = std::move (inst);
                }
                else
                {
                    lastStatus = "Could not load " + desc.name + ": " + err;
                    t.pluginDesc.clear(); t.pluginState.clear();
                    change[i] = i < slots.size() && slots[i]->desc.isNotEmpty();
                }
            }
            else { t.pluginDesc.clear(); }
        }
    }
    std::vector<std::unique_ptr<juce::AudioPluginInstance>> old;
    {
        const juce::ScopedLock sl (slotLock);
        while (slots.size() < n)
        {
            auto s = std::make_unique<Slot>();
            s->synth.prepare (sampleRateHz);
            s->buffer.setSize (2, blockSize);
            s->midi.ensureSize (2048);
            s->strip.prepare (sampleRateHz, blockSize);
            slots.push_back (std::move (s));
        }
        while (slots.size() > n) slots.pop_back();
        for (size_t i = 0; i < n; ++i)
        {
            auto& s = *slots[i];
            if (change[i])
            {
                old.push_back (std::move (s.plugin));
                s.plugin = std::move (newInst[i]);
                s.desc = juce::String (loop.tracks[i].pluginDesc);
                s.sounding.reset();
            }
            const auto& p = loop.tracks[i].patch;
            const juce::String key = juce::String (juce::String (patchToJson (p)).hashCode64());
            if (key != s.patchKey) { s.synth.setPatch (p); s.patchKey = key; }
        }
    }
    old.clear();
}

//==============================================================================
bool DungeonRogueProcessor::loadPluginForTrack (int index, const juce::PluginDescription& desc, juce::String& error)
{
    if (index < 0 || index >= (int) loop.tracks.size()) return false;
    auto inst = formatManager.createPluginInstance (desc, sampleRateHz, blockSize, error);
    if (inst == nullptr) return false;
    if (! inst->getPluginDescription().isInstrument && inst->getTotalNumOutputChannels() == 0)
    {
        error = desc.name + " has no audio outputs.";
        return false;
    }
    inst->enableAllBuses();
    inst->prepareToPlay (sampleRateHz, blockSize);
    beginEdit();
    auto& t = loop.tracks[(size_t) index];
    if (auto xml = desc.createXml()) t.pluginDesc = xml->toString (juce::XmlElement::TextFormat().singleLine()).toStdString();
    t.pluginState.clear();
    {
        std::unique_ptr<juce::AudioPluginInstance> old;
        const juce::ScopedLock sl (slotLock);
        auto& s = *slots[(size_t) index];
        old = std::move (s.plugin);
        s.plugin = std::move (inst);
        s.desc = juce::String (t.pluginDesc);
        s.sounding.reset();
    }
    endEdit();
    return true;
}

void DungeonRogueProcessor::clearPluginForTrack (int index)
{
    if (index < 0 || index >= (int) loop.tracks.size()) return;
    beginEdit();
    loop.tracks[(size_t) index].pluginDesc.clear();
    loop.tracks[(size_t) index].pluginState.clear();
    endEdit();
}

juce::AudioPluginInstance* DungeonRogueProcessor::getTrackPlugin (int index)
{
    if (index < 0 || index >= (int) slots.size()) return nullptr;
    return slots[(size_t) index]->plugin.get();
}

juce::String DungeonRogueProcessor::describeInstrument (int index)
{
    if (auto* p = getTrackPlugin (index)) return p->getName();
    if (index >= 0 && index < (int) loop.tracks.size()) return "Synth: " + juce::String (loop.tracks[(size_t) index].patch.name);
    return {};
}

void DungeonRogueProcessor::captureTrackPluginStates()
{
    const juce::ScopedLock sl (slotLock);
    for (size_t i = 0; i < loop.tracks.size() && i < slots.size(); ++i)
        if (auto* p = slots[i]->plugin.get())
        {
            juce::MemoryBlock mb;
            p->getStateInformation (mb);
            loop.tracks[i].pluginState = mb.toBase64Encoding().toStdString();
        }
}

void DungeonRogueProcessor::restorePluginsFromLoop()
{
    {
        const juce::ScopedLock sl (slotLock);
        for (auto& s : slots) { s->plugin.reset(); s->desc.clear(); }
    }
    endEdit();
}

juce::String DungeonRogueProcessor::saveInstrumentState()
{
    captureTrackPluginStates();
    auto arr = juce::Array<juce::var>();
    for (auto& t : loop.tracks)
    {
        auto* o = new juce::DynamicObject();
        o->setProperty ("track", juce::String (t.name));
        o->setProperty ("role", juce::String (roleName (t.role)));
        o->setProperty ("pluginDesc", juce::String (t.pluginDesc));
        o->setProperty ("pluginState", juce::String (t.pluginState));
        o->setProperty ("patch", juce::JSON::parse (juce::String (patchToJson (t.patch))));
        arr.add (juce::var (o));
    }
    auto* root = new juce::DynamicObject();
    root->setProperty ("format", "DungeonRogueInstrumentState");
    root->setProperty ("version", 1);
    root->setProperty ("tracks", arr);
    return juce::JSON::toString (juce::var (root));
}

bool DungeonRogueProcessor::loadInstrumentState (const juce::String& json, juce::String& error)
{
    auto v = juce::JSON::parse (json);
    if (v.getProperty ("format", "") != "DungeonRogueInstrumentState") { error = "Not a Dungeon Rogue instrument state file."; return false; }
    auto* arr = v.getProperty ("tracks", {}).getArray();
    if (arr == nullptr) { error = "No tracks in file."; return false; }
    beginEdit();
    for (int i = 0; i < arr->size(); ++i)
    {
        const auto& e = arr->getReference (i);
        if (i >= (int) loop.tracks.size())
        {
            Track t = gen::makeTrack (roleFromName (e.getProperty ("role", "Melody").toString().toStdString()), loop.mood);
            gen::randomPresetForTrack (loop, t, (uint32_t) juce::Random::getSystemRandom().nextInt());
            loop.tracks.push_back (t);
        }
        auto& t = loop.tracks[(size_t) i];
        t.pluginDesc = e.getProperty ("pluginDesc", "").toString().toStdString();
        t.pluginState = e.getProperty ("pluginState", "").toString().toStdString();
        SynthPatch p;
        if (patchFromJson (juce::JSON::toString (e.getProperty ("patch", {})).toStdString(), p)) t.patch = p;
    }
    {
        const juce::ScopedLock sl (slotLock);
        for (auto& s : slots) { s->plugin.reset(); s->desc.clear(); }
    }
    endEdit();
    return true;
}

void DungeonRogueProcessor::saveKnownPlugins()
{
    if (auto xml = knownPlugins.createXml())
        drui::settings().setValue ("knownPlugins", xml.get());
    drui::settings().saveIfNeeded();
}

void DungeonRogueProcessor::loadKnownPlugins()
{
    if (auto xml = drui::settings().getXmlValue ("knownPlugins"))
        knownPlugins.recreateFromXml (*xml);
}

//==============================================================================
void DungeonRogueProcessor::setPlaying (bool shouldPlay)
{
    if (! shouldPlay) stopRequested = true;
    else { positionBeats = startBeat.load(); uiPosition = positionBeats; }
    playing = shouldPlay;
    if (! shouldPlay) patternMode = patternMode.load(); // keep mode until stopPattern
}

double DungeonRogueProcessor::getPositionSeconds() const
{
    const double bpm = patternMode ? patternRefBpm : loop.effectiveBpm();
    return uiPosition.load() * 60.0 / juce::jmax (1.0, bpm);
}

void DungeonRogueProcessor::playPattern (const Pattern& p)
{
    if (p.blocks.empty()) return;
    Loop merged;
    merged.tsNum = 4; merged.tsDen = 4;
    std::map<int, size_t> roleTrack;
    double offsetSec = 0.0;
    bool first = true;
    for (auto& b : p.blocks)
    {
        Loop bl;
        if (! loopFromJson (b.loopJson, bl)) continue;
        if (first) { patternRefBpm = bl.effectiveBpm(); merged.bpm = patternRefBpm; merged.key = bl.key; merged.scale = bl.scale; first = false; }
        const double toRef = patternRefBpm / 60.0;
        for (int r = 0; r < juce::jmax (1, b.repeats); ++r)
        {
            for (auto& t : bl.tracks)
            {
                if (! trackAudible (bl, t)) continue;
                auto it = roleTrack.find ((int) t.role);
                if (it == roleTrack.end())
                {
                    Track nt = t;
                    nt.notes.clear(); nt.range = 1.0; nt.density = 0.5; nt.strum = 0.0; nt.mute = nt.solo = false;
                    merged.tracks.push_back (nt);
                    it = roleTrack.emplace ((int) t.role, merged.tracks.size() - 1).first;
                }
                auto& mt = merged.tracks[it->second];
                for (auto n : effectiveNotes (bl, t))
                {
                    const double sSec = offsetSec + n.start * 60.0 / bl.effectiveBpm();
                    const double lSec = n.length * 60.0 / bl.effectiveBpm();
                    n.start = sSec * toRef; n.length = lSec * toRef;
                    mt.notes.push_back (n);
                }
            }
            offsetSec += bl.seconds();
        }
    }
    if (merged.tracks.empty()) return;
    const double totalBeats = offsetSec * patternRefBpm / 60.0;
    merged.bars = (int) std::ceil (totalBeats / 4.0);
    auto snap = buildSnapshot (merged);
    snap->lengthBeats = totalBeats;
    snap->bpm = patternRefBpm; snap->speed = 1.0;
    patternLength = totalBeats;
    {
        const juce::ScopedLock sl (slotLock);
        patternSlots.clear();
        for (auto& t : merged.tracks)
        {
            auto s = std::make_unique<Slot>();
            s->synth.prepare (sampleRateHz);
            s->synth.setPatch (t.patch);
            s->buffer.setSize (2, blockSize);
            s->midi.ensureSize (2048);
            s->strip.prepare (sampleRateHz, blockSize);
            patternSlots.push_back (std::move (s));
        }
    }
    {
        const juce::SpinLock::ScopedLockType l (snapLock);
        pendingPatternSnap = snap;
    }
    stopRequested = true;
    patternMode = true;
    positionBeats = 0.0;
    playing = true;
}

void DungeonRogueProcessor::setPattern (const Pattern& p)
{
    const juce::ScopedLock cl (cacheLock);
    patternCache = patternToJson (p);
}

Pattern DungeonRogueProcessor::getPattern() const
{
    Pattern p;
    const juce::ScopedLock cl (cacheLock);
    if (! patternCache.empty()) patternFromJson (patternCache, p);
    return p;
}

void DungeonRogueProcessor::stopPattern()
{
    stopRequested = true;
    playing = false;
    patternMode = false;
}

std::vector<DungeonRogueProcessor::RecEvent> DungeonRogueProcessor::popRecorded()
{
    std::vector<RecEvent> out;
    const auto scope = recFifo.read (recFifo.getNumReady());
    for (int i = 0; i < scope.blockSize1; ++i) out.push_back (recBuffer[(size_t) (scope.startIndex1 + i)]);
    for (int i = 0; i < scope.blockSize2; ++i) out.push_back (recBuffer[(size_t) (scope.startIndex2 + i)]);
    return out;
}

std::vector<DungeonRogueProcessor::CCEvent> DungeonRogueProcessor::popLearnEvents()
{
    std::vector<CCEvent> out;
    const auto scope = ccFifo.read (ccFifo.getNumReady());
    for (int i = 0; i < scope.blockSize1; ++i) out.push_back (ccBuffer[(size_t) (scope.startIndex1 + i)]);
    for (int i = 0; i < scope.blockSize2; ++i) out.push_back (ccBuffer[(size_t) (scope.startIndex2 + i)]);
    return out;
}

//==============================================================================
void DungeonRogueProcessor::allNotesOff (juce::MidiBuffer* out)
{
    for (auto* set : { &slots, &patternSlots })
        for (size_t i = 0; i < set->size(); ++i)
        {
            auto& s = *(*set)[i];
            for (int p = 0; p < 128; ++p)
                if (s.sounding[(size_t) p])
                {
                    s.midi.addEvent (juce::MidiMessage::noteOff (1, p), 0);
                    if (out) out->addEvent (juce::MidiMessage::noteOff ((int) (i % 16) + 1, p), 0);
                }
            s.sounding.reset();
        }
}

void DungeonRogueProcessor::renderSlot (Slot& s, int n, double bpm)
{
    if (s.buffer.getNumSamples() < n || s.buffer.getNumChannels() < 2) s.buffer.setSize (2, n, false, false, true);
    if (s.plugin != nullptr)
    {
        const int ch = juce::jmax (2, s.plugin->getTotalNumInputChannels(), s.plugin->getTotalNumOutputChannels());
        if (s.buffer.getNumChannels() < ch) s.buffer.setSize (ch, juce::jmax (n, s.buffer.getNumSamples()), false, false, true);
        juce::AudioBuffer<float> view (s.buffer.getArrayOfWritePointers(), ch, n);
        view.clear();
        s.plugin->processBlock (view, s.midi);
        if (s.plugin->getTotalNumOutputChannels() == 1) s.buffer.copyFrom (1, 0, s.buffer, 0, 0, n);
        return;
    }
    s.synth.setTempo (bpm);
    float* L = s.buffer.getWritePointer (0);
    float* R = s.buffer.getWritePointer (1);
    int pos = 0;
    for (const auto meta : s.midi)
    {
        const int smp = juce::jlimit (0, n, meta.samplePosition);
        if (smp > pos) { s.synth.render (L + pos, R + pos, smp - pos); pos = smp; }
        const auto m = meta.getMessage();
        if (m.isNoteOn()) s.synth.noteOn (m.getNoteNumber(), m.getVelocity());
        else if (m.isNoteOff()) s.synth.noteOff (m.getNoteNumber());
        else if (m.isAllNotesOff() || m.isAllSoundOff()) s.synth.allNotesOff (m.isAllSoundOff());
    }
    if (pos < n) s.synth.render (L + pos, R + pos, n - pos);
}

void DungeonRogueProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();

    {
        const juce::SpinLock::ScopedTryLockType l (snapLock);
        if (l.isLocked())
        {
            if (pendingSnap != nullptr)
            {
                if (currentSnap != nullptr && trash.size() < trash.capacity()) trash.push_back (currentSnap);
                currentSnap = std::move (pendingSnap);
            }
            if (pendingLive != nullptr) liveSettings = std::move (pendingLive);
            if (pendingPatternSnap != nullptr)
            {
                if (patternSnap != nullptr && trash.size() < trash.capacity()) trash.push_back (patternSnap);
                patternSnap = std::move (pendingPatternSnap);
            }
        }
    }

    const juce::ScopedTryLock sl (slotLock);
    if (! sl.isLocked() || currentSnap == nullptr) { midiMessages.clear(); return; }

    keyboardState.processNextMidiBuffer (midiMessages, 0, n, true);

    const bool pat = patternMode && patternSnap != nullptr;
    auto& snap = pat ? *patternSnap : *currentSnap;
    auto& useSlots = pat ? patternSlots : slots;
    auto& out = outMidi;
    out.clear();

    for (auto& s : slots) s->midi.clear();
    for (auto& s : patternSlots) s->midi.clear();

    if (panicRequested.exchange (false))
    {
        allNotesOff (&out);
        for (auto* set : { &slots, &patternSlots })
            for (auto& s : *set)
            {
                s->synth.allNotesOff (true);
                for (int ch = 1; ch <= 16; ++ch)
                {
                    s->midi.addEvent (juce::MidiMessage::allNotesOff (ch), 0);
                    s->midi.addEvent (juce::MidiMessage::allSoundOff (ch), 0);
                }
            }
        for (int ch = 1; ch <= 16; ++ch) out.addEvent (juce::MidiMessage::allNotesOff (ch), 0);
    }
    if (stopRequested.exchange (false)) allNotesOff (&out);
    if (const double sk = seekRequest.exchange (-1.0); sk >= 0.0)
    {
        allNotesOff (&out);
        positionBeats = sk;
        uiPosition = sk;
    }

    // ---- transport
    double bpm = snap.bpm * snap.speed;
    bool play = playing.load();
    const double L = juce::jmax (0.25, snap.lengthBeats);
    if (hostSync && ! pat)
    {
        if (auto* ph = getPlayHead())
            if (auto pos = ph->getPosition())
            {
                hostIsPlaying = pos->getIsPlaying();
                if (auto b = pos->getBpm()) { hostBpm = *b; bpm = *b * snap.speed; }
                if (pos->getIsPlaying())
                {
                    if (auto ppq = pos->getPpqPosition()) positionBeats = std::fmod (*ppq * snap.speed, L);
                    play = true;
                }
                else play = false;
            }
    }
    if (wasPlaying && ! play) allNotesOff (&out);
    wasPlaying = play;

    const double bps = bpm / 60.0 / sampleRateHz; // beats per sample
    const double start = std::fmod (positionBeats, L);
    const double end = start + n * bps;

    // ---- sequenced events
    if (play)
    {
        for (size_t i = 0; i < snap.tracks.size() && i < useSlots.size(); ++i)
        {
            auto& tp = snap.tracks[i];
            auto& s = *useSlots[i];
            auto emit = [&] (const PlayEvent& e, double offsetBeats)
            {
                const int smp = juce::jlimit (0, n - 1, (int) ((e.beat + offsetBeats - start) / bps));
                if (e.velocity > 0)
                {
                    if (! tp.audible) return;
                    if (s.sounding[(size_t) e.pitch]) s.midi.addEvent (juce::MidiMessage::noteOff (1, e.pitch), smp);
                    s.midi.addEvent (juce::MidiMessage::noteOn (1, e.pitch, (juce::uint8) e.velocity), smp);
                    out.addEvent (juce::MidiMessage::noteOn ((int) (i % 16) + 1, e.pitch, (juce::uint8) e.velocity), smp);
                    s.sounding.set ((size_t) e.pitch);
                }
                else if (s.sounding[(size_t) e.pitch])
                {
                    s.midi.addEvent (juce::MidiMessage::noteOff (1, e.pitch), smp);
                    out.addEvent (juce::MidiMessage::noteOff ((int) (i % 16) + 1, e.pitch), smp);
                    s.sounding.reset ((size_t) e.pitch);
                }
            };
            if (end <= L) eventsInRange (tp.events, start, end, [&] (const PlayEvent& e) { emit (e, 0.0); });
            else
            {
                eventsInRange (tp.events, start, L, [&] (const PlayEvent& e) { emit (e, 0.0); });
                eventsInRange (tp.events, 0.0, end - L, [&] (const PlayEvent& e) { emit (e, L); });
            }
            if (! tp.audible && s.sounding.any())
            {
                for (int p = 0; p < 128; ++p)
                    if (s.sounding[(size_t) p]) s.midi.addEvent (juce::MidiMessage::noteOff (1, p), 0);
                s.sounding.reset();
            }
        }
    }

    // ---- live input: thru to the active track, recording, MIDI learn
    const int thru = auditionTrack >= 0 ? auditionTrack.load() : activeTrack.load();
    for (const auto meta : midiMessages)
    {
        const auto m = meta.getMessage();
        if (m.isController())
        {
            const int cc = m.getControllerNumber();
            const int target = learnTarget.load();
            if (target >= 0)
            {
                learnCC[(size_t) target] = cc;
                learnTarget = -1;
                const auto w = ccFifo.write (1);
                if (w.blockSize1 > 0) ccBuffer[(size_t) w.startIndex1] = { -1 - target, cc };
                continue;
            }
            for (int a = 0; a < NumLearnActions; ++a)
                if (learnCC[(size_t) a] == cc)
                {
                    const auto w = ccFifo.write (1);
                    if (w.blockSize1 > 0) ccBuffer[(size_t) w.startIndex1] = { a, m.getControllerValue() };
                }
            continue;
        }
        if (! (m.isNoteOn() || m.isNoteOff())) continue;
        processLiveInput (m, meta.samplePosition, n, bps, start, L, play && ! pat, pat ? -1 : thru, out);
    }
    advanceLive (n, bps, start, L, play && ! pat, pat ? -1 : thru, out);

    // ---- render instruments
    float* outL = buffer.getWritePointer (0);
    float* outR = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    for (size_t i = 0; i < useSlots.size(); ++i)
    {
        auto& s = *useSlots[i];
        renderSlot (s, n, bpm);
        if (i < snap.tracks.size()) s.strip.set (snap.tracks[i].mix, snap.tracks[i].volume, snap.tracks[i].pan, bpm);
        float* sl0 = s.buffer.getWritePointer (0);
        float* sr0 = s.buffer.getWritePointer (1);
        s.strip.process (sl0, sr0, n);
        for (int k = 0; k < n; ++k)
        {
            outL[k] += sl0[k];
            if (outR) outR[k] += sr0[k];
        }
    }
    // keep the other slot set alive (release tails) when switching modes
    if (! pat)
        for (auto& s : patternSlots) { s->midi.clear(); }

    // ---- metronome
    if (metronome && play)
    {
        const double beatLen = snap.barBeats >= 3 && (int) snap.barBeats % 3 == 0 && snap.barBeats != 3 ? 1.5 : 1.0;
        for (int k = 0; k < n; ++k)
        {
            const double b0 = start + k * bps, b1 = b0 + bps;
            if (std::floor (b1 / beatLen) != std::floor (b0 / beatLen) || (k == 0 && std::fmod (b0, beatLen) < bps))
            {
                const bool bar = std::fmod (std::floor (b1 / beatLen) * beatLen, snap.barBeats) < 1e-6;
                clickFreq = bar ? 1500.0f : 1000.0f;
                clickRemaining = (int) (sampleRateHz * 0.03);
                clickPhase = 0;
            }
            if (clickRemaining > 0)
            {
                const float env = (float) clickRemaining / (float) (sampleRateHz * 0.03);
                const float v = 0.25f * env * (float) std::sin (clickPhase);
                clickPhase += juce::MathConstants<double>::twoPi * clickFreq / sampleRateHz;
                --clickRemaining;
                outL[k] += v; if (outR) outR[k] += v;
            }
        }
    }

    // master bus: trim -> dynamic EQ -> -1 dBFS brickwall limiter
    masterBus.set (snap.master);
    masterBus.process (outL, outR != nullptr ? outR : outL, n);

    if (play)
    {
        positionBeats = std::fmod (start + n * bps, L);
        uiPosition = positionBeats;
    }
    midiMessages.swapWith (out);
}

//==============================================================================
dr::StereoBuffer DungeonRogueProcessor::renderOffline (const Loop& l, int repeats, double tail, double sr, std::function<bool (float)> progress)
{
    StereoBuffer outBuf;
    outBuf.sampleRate = sr;
    const double spb = 60.0 / l.effectiveBpm() * sr;
    const double L = l.lengthBeats();
    const size_t body = (size_t) std::ceil (L * repeats * spb);
    const size_t total = body + (size_t) (tail * sr);
    outBuf.resize (total);
    const int bs = 512;

    suspendProcessing (true);
    {
        const juce::ScopedLock sl (slotLock);
        for (size_t ti = 0; ti < l.tracks.size(); ++ti)
        {
            const auto& t = l.tracks[ti];
            if (! trackAudible (l, t) || t.notes.empty()) continue;
            auto ev = buildEvents (l, t);
            juce::AudioPluginInstance* plug = ti < slots.size() ? slots[ti]->plugin.get() : nullptr;
            DungeonSynth synth;
            synth.prepare (sr); synth.setPatch (t.patch); synth.setTempo (l.effectiveBpm());
            ChannelStrip strip;
            strip.prepare (sr, bs);
            strip.set (t.mix, t.volume, t.pan, l.effectiveBpm());
            if (plug) { plug->releaseResources(); plug->setNonRealtime (true); plug->prepareToPlay (sr, bs); plug->reset(); }
            juce::AudioBuffer<float> buf (juce::jmax (2, plug ? juce::jmax (plug->getTotalNumInputChannels(), plug->getTotalNumOutputChannels()) : 2), bs);
            size_t evIdx = 0; int rep = 0;
            for (size_t s = 0; s < total; s += bs)
            {
                const int n = (int) std::min<size_t> (bs, total - s);
                juce::MidiBuffer mb;
                while (rep < repeats && evIdx < ev.size())
                {
                    const double smp = (ev[evIdx].beat + rep * L) * spb;
                    if (smp >= (double) (s + (size_t) n)) break;
                    const int off = juce::jlimit (0, n - 1, (int) (smp - (double) s));
                    const auto& e = ev[evIdx];
                    mb.addEvent (e.velocity > 0 ? juce::MidiMessage::noteOn (1, e.pitch, (juce::uint8) e.velocity) : juce::MidiMessage::noteOff (1, e.pitch), off);
                    if (++evIdx >= ev.size()) { evIdx = 0; ++rep; }
                }
                buf.clear();
                if (plug)
                {
                    juce::AudioBuffer<float> view (buf.getArrayOfWritePointers(), buf.getNumChannels(), n);
                    plug->processBlock (view, mb);
                }
                else
                {
                    float* bl = buf.getWritePointer (0); float* br = buf.getWritePointer (1);
                    int pos = 0;
                    for (const auto meta : mb)
                    {
                        if (meta.samplePosition > pos) { synth.render (bl + pos, br + pos, meta.samplePosition - pos); pos = meta.samplePosition; }
                        const auto m = meta.getMessage();
                        if (m.isNoteOn()) synth.noteOn (m.getNoteNumber(), m.getVelocity()); else if (m.isNoteOff()) synth.noteOff (m.getNoteNumber());
                    }
                    if (pos < n) synth.render (bl + pos, br + pos, n - pos);
                }
                if (plug && plug->getTotalNumOutputChannels() == 1) buf.copyFrom (1, 0, buf, 0, 0, n);
                float* r0 = buf.getWritePointer (0);
                float* r1 = buf.getWritePointer (1);
                strip.process (r0, r1, n);
                for (int k = 0; k < n; ++k) { outBuf.L[s + (size_t) k] += r0[k]; outBuf.R[s + (size_t) k] += r1[k]; }
                if (progress && (s / bs) % 64 == 0)
                    if (! progress ((float) ((ti + (double) s / (double) total) / (double) l.tracks.size()))) break;
            }
            if (plug) { plug->releaseResources(); plug->setNonRealtime (false); plug->prepareToPlay (sampleRateHz, blockSize); plug->reset(); }
        }
    }
    suspendProcessing (false);
    {
        MasterBus mb;
        mb.prepare (sr, bs);
        mb.set (l.master);
        for (size_t i = 0; i < outBuf.size(); i += (size_t) bs)
            mb.process (outBuf.L.data() + i, outBuf.R.data() + i, (int) std::min<size_t> ((size_t) bs, outBuf.size() - i));
    }
    return outBuf;
}

//==============================================================================
void DungeonRogueProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    Loop copy;
    {
        std::string json;
        { const juce::ScopedLock cl (cacheLock); json = stateCache; }
        loopFromJson (json, copy);
    }
    {
        const juce::ScopedLock sl (slotLock);
        for (size_t i = 0; i < copy.tracks.size() && i < slots.size(); ++i)
            if (auto* p = slots[i]->plugin.get())
            {
                juce::MemoryBlock mb;
                p->getStateInformation (mb);
                copy.tracks[i].pluginState = mb.toBase64Encoding().toStdString();
            }
    }
    auto* o = new juce::DynamicObject();
    o->setProperty ("format", "DungeonRogueSession");
    o->setProperty ("loop", juce::String (loopToJson (copy, false)));
    {
        const juce::ScopedLock cl (cacheLock);
        o->setProperty ("pattern", juce::String (patternCache));
    }
    o->setProperty ("hostSync", hostSync.load());
    o->setProperty ("metronome", metronome.load());
    o->setProperty ("selectAll", selectAll.load());
    const auto text = juce::JSON::toString (juce::var (o), true);
    dest.replaceAll (text.toRawUTF8(), text.getNumBytesAsUTF8());
}

void DungeonRogueProcessor::setStateInformation (const void* data, int size)
{
    const juce::String text = juce::String::fromUTF8 ((const char*) data, size);
    auto v = juce::JSON::parse (text);
    if (v.getProperty ("format", "") != "DungeonRogueSession") return;
    Loop l;
    if (! loopFromJson (v.getProperty ("loop", "").toString().toStdString(), l)) return;
    hostSync = (bool) v.getProperty ("hostSync", false);
    metronome = (bool) v.getProperty ("metronome", false);
    selectAll = (bool) v.getProperty ("selectAll", false);
    {
        const juce::ScopedLock cl (cacheLock);
        patternCache = v.getProperty ("pattern", "").toString().toStdString();
    }
    auto apply = [this, l]
    {
        loop = l;
        history.clear();
        restorePluginsFromLoop();
        if (onStateRestored) onStateRestored();
    };
    if (juce::MessageManager::existsAndIsCurrentThread()) apply();
    else juce::MessageManager::callAsync (apply);
}

//==============================================================================
const dr::Meter* DungeonRogueProcessor::trackMeter (int index) const
{
    if (index < 0 || index >= (int) slots.size()) return nullptr;
    return &slots[(size_t) index]->strip.meter;
}

void DungeonRogueProcessor::startGainStaging()
{
    for (auto& s : slots) s->strip.meter.resetMax();
    masterBus.maxPreLimiterPeak = 0.0f;
    masterBus.meter.resetMax();
}

juce::String DungeonRogueProcessor::finishGainStaging()
{
    beginEdit();
    double deltaSum = 0; int measured = 0;
    juce::String summary;
    for (size_t i = 0; i < loop.tracks.size() && i < slots.size(); ++i)
    {
        const float raw = slots[i]->strip.meter.maxRawPeak.load();
        if (raw < 1.0e-4f) continue;   // silent track: leave it alone
        auto& t = loop.tracks[i];
        const float rawDb = dr::gainToDb (raw);
        const float newTrim = juce::jlimit (-36.0f, 12.0f, -9.0f - rawDb);
        deltaSum += newTrim - t.mix.trimDb;
        ++measured;
        t.mix.trimDb = std::round (newTrim * 2.0f) / 2.0f;
        summary << t.name << ": " << juce::String (t.mix.trimDb, 1) << " dB   ";
    }
    const float pre = masterBus.maxPreLimiterPeak.load();
    if (measured > 0 && pre > 1.0e-4f)
    {
        const double preTrimPeak = dr::gainToDb (pre) - loop.master.trimDb + deltaSum / measured;
        loop.master.trimDb = (float) juce::jlimit (-24.0, 6.0, std::round ((-6.0 - preTrimPeak) * 2.0) / 2.0);
        summary << "| Master trim " << juce::String (loop.master.trimDb, 1) << " dB";
    }
    endEdit();
    return measured > 0 ? summary : juce::String ("Nothing was playing - press Play first.");
}

void DungeonRogueProcessor::randomizeTrackInstrument (int index)
{
    if (index < 0 || index >= (int) loop.tracks.size()) return;
    if (auto* p = getTrackPlugin (index))
    {
        const int n = p->getNumPrograms();
        if (n > 1)
        {
            p->setCurrentProgram (juce::Random::getSystemRandom().nextInt (n));
            lastStatus = p->getName() + ": " + p->getProgramName (p->getCurrentProgram());
        }
        else lastStatus = p->getName() + " exposes no presets to choose from.";
        sendChangeMessage();
        return;
    }
    beginEdit();
    auto& t = loop.tracks[(size_t) index];
    t.patch = gen::randomPatchForRole (t.role, loop.mood, (uint32_t) juce::Random::getSystemRandom().nextInt());
    endEdit();
}

void DungeonRogueProcessor::setLiveInput (bool chord, int chordType, bool assist, const std::string& preset)
{
    auto ls = std::make_shared<LiveSettings>();
    ls->chord = chord;
    ls->chordType = chordType;
    if (assist)
    {
        auto& lib = PresetLibrary::get();
        if (preset.rfind ("Arp: ", 0) == 0)
        {
            for (auto& a : lib.arpAssist)
                if (a.name == preset.substr (5)) { ls->assistKind = 1; ls->seq = a.seq; ls->step = a.step; ls->gate = a.gate; }
        }
        else if (preset.rfind ("Motif: ", 0) == 0)
        {
            if (auto* m = lib.findPart (preset.substr (7)); m != nullptr && ! m->notes.empty())
            { ls->assistKind = 2; ls->motif = m->notes; ls->motifLen = m->lengthBeats; }
        }
    }
    const juce::SpinLock::ScopedLockType l (snapLock);
    pendingLive = ls;
}

void DungeonRogueProcessor::seekTo (double beat)
{
    beat = juce::jlimit (0.0, juce::jmax (0.0, loop.lengthBeats() - 0.001), beat);
    if (playing) seekRequest = beat;
    else { startBeat = beat; uiPosition = beat; }
}

//==============================================================================
void DungeonRogueProcessor::emitLive (int pitch, int vel, int smp, double startBeatOfBlock, double bps, double L, bool play, int thru, juce::MidiBuffer& out)
{
    pitch = juce::jlimit (0, 127, pitch);
    smp = juce::jmax (0, smp);
    auto& cnt = live.outCount[(size_t) pitch];
    if (vel > 0)
    {
        if (cnt > 0)
        {
            if (thru >= 0 && thru < (int) slots.size()) slots[(size_t) thru]->midi.addEvent (juce::MidiMessage::noteOff (1, pitch), smp);
            out.addEvent (juce::MidiMessage::noteOff (1, pitch), smp);
        }
        ++cnt;
        if (thru >= 0 && thru < (int) slots.size()) slots[(size_t) thru]->midi.addEvent (juce::MidiMessage::noteOn (1, pitch, (juce::uint8) juce::jlimit (1, 127, vel)), smp);
        out.addEvent (juce::MidiMessage::noteOn (1, pitch, (juce::uint8) juce::jlimit (1, 127, vel)), smp);
    }
    else
    {
        if (cnt <= 0) return;
        if (--cnt > 0) return;
        if (thru >= 0 && thru < (int) slots.size()) slots[(size_t) thru]->midi.addEvent (juce::MidiMessage::noteOff (1, pitch), smp);
        out.addEvent (juce::MidiMessage::noteOff (1, pitch), smp);
    }
    if (recording && play)
    {
        const auto w = recFifo.write (1);
        if (w.blockSize1 > 0) recBuffer[(size_t) w.startIndex1] = { std::fmod (startBeatOfBlock + smp * bps, L), pitch, vel };
    }
}

void DungeonRogueProcessor::processLiveInput (const juce::MidiMessage& m, int smp, int n, double bps, double start, double L, bool play, int thru, juce::MidiBuffer& out)
{
    juce::ignoreUnused (n);
    const LiveSettings def;
    const LiveSettings& ls = liveSettings != nullptr ? *liveSettings : def;
    const int key = m.getNoteNumber();
    const dr::KeyScale ks { currentSnap ? currentSnap->key : 2, currentSnap ? currentSnap->scale : 1 };
    const double now = live.clock + smp * bps;
    if (m.isNoteOn())
    {
        int ps[6]; int cnt = 1; ps[0] = key;
        if (ls.chord) cnt = gen::chordPitches (ks, key, ls.chordType, ps);
        live.chordCount[(size_t) key] = cnt;
        for (int i = 0; i < cnt; ++i) live.chordOf[(size_t) key][(size_t) i] = ps[i];
        const int vel = m.getVelocity();
        if (ls.assistKind == 1 && ! ls.seq.empty())
        {
            if (live.numHeld == 0) { live.nextStep = now; live.stepIdx = 0; }
            for (int i = 0; i < cnt && live.numHeld < (int) live.held.size(); ++i)
            {
                bool exists = false;
                for (int h = 0; h < live.numHeld; ++h) if (live.held[(size_t) h] == ps[i]) exists = true;
                if (! exists) live.held[(size_t) live.numHeld++] = ps[i];
            }
            std::sort (live.held.begin(), live.held.begin() + live.numHeld);
        }
        else if (ls.assistKind == 2 && ! ls.motif.empty())
        {
            const int d = ks.midiToDegree (key);
            const int base = ls.motif.front().deg;
            for (auto& mn : ls.motif)
            {
                if (live.numPend + 2 > (int) live.pend.size()) break;
                const int p = ks.degreeToMidi (d + (int) std::lround ((mn.deg - base) * ks.size() / 7.0));
                const int v = juce::jlimit (20, 127, mn.velocity * vel / 100);
                live.pend[(size_t) live.numPend++] = { now + mn.start, p, v, key };
                live.pend[(size_t) live.numPend++] = { now + mn.start + mn.length * 0.95, p, 0, key };
            }
        }
        else
            for (int i = 0; i < cnt; ++i) emitLive (ps[i], vel, smp, start, bps, L, play, thru, out);
    }
    else
    {
        const int cnt = live.chordCount[(size_t) key];
        if (ls.assistKind == 1)
        {
            for (int i = 0; i < cnt; ++i)
                for (int h = 0; h < live.numHeld; ++h)
                    if (live.held[(size_t) h] == live.chordOf[(size_t) key][(size_t) i])
                    {
                        for (int k = h; k < live.numHeld - 1; ++k) live.held[(size_t) k] = live.held[(size_t) k + 1];
                        --live.numHeld;
                        break;
                    }
            if (live.numHeld == 0 && live.arpNote >= 0) { emitLive (live.arpNote, 0, smp, start, bps, L, play, thru, out); live.arpNote = -1; }
        }
        else if (ls.assistKind == 2)
        {
            // drop pending motif notes for this key; release the ones already sounding
            int w = 0;
            for (int i = 0; i < live.numPend; ++i)
            {
                auto& p = live.pend[(size_t) i];
                if (p.srcKey == key)
                {
                    if (p.vel == 0) emitLive (p.pitch, 0, smp, start, bps, L, play, thru, out);
                    continue;
                }
                live.pend[(size_t) w++] = p;
            }
            live.numPend = w;
        }
        else
            for (int i = 0; i < cnt; ++i) emitLive (live.chordOf[(size_t) key][(size_t) i], 0, smp, start, bps, L, play, thru, out);
        live.chordCount[(size_t) key] = 0;
    }
}

void DungeonRogueProcessor::advanceLive (int n, double bps, double start, double L, bool play, int thru, juce::MidiBuffer& out)
{
    const LiveSettings def;
    const LiveSettings& ls = liveSettings != nullptr ? *liveSettings : def;
    const double end = live.clock + n * bps;
    // arpeggiator
    if (ls.assistKind == 1 && live.numHeld > 0 && ! ls.seq.empty())
    {
        while (live.nextStep < end)
        {
            const int smp = (int) ((live.nextStep - live.clock) / bps);
            if (live.arpNote >= 0) emitLive (live.arpNote, 0, smp, start, bps, L, play, thru, out);
            const int idx = ls.seq[(size_t) (live.stepIdx % (int) ls.seq.size())];
            const int oct = dr::floorDiv (idx, 4), t = dr::floorMod (idx, 4);
            const int p = live.held[(size_t) (t % live.numHeld)] + 12 * (oct + t / live.numHeld);
            live.arpNote = juce::jlimit (0, 127, p);
            emitLive (live.arpNote, live.stepIdx % (int) ls.seq.size() == 0 ? 100 : 84, smp, start, bps, L, play, thru, out);
            if (live.numPend < (int) live.pend.size()) live.pend[(size_t) live.numPend++] = { live.nextStep + ls.step * ls.gate, live.arpNote, 0, -2 };
            live.nextStep += ls.step;
            ++live.stepIdx;
        }
    }
    // scheduled events (motif notes and arp gates)
    int w = 0;
    for (int i = 0; i < live.numPend; ++i)
    {
        auto p = live.pend[(size_t) i];
        if (p.beat < end)
        {
            const int smp = (int) juce::jmax (0.0, (p.beat - live.clock) / bps);
            if (p.srcKey == -2) { if (live.arpNote == p.pitch) { emitLive (p.pitch, 0, smp, start, bps, L, play, thru, out); live.arpNote = -1; } }
            else emitLive (p.pitch, p.vel, smp, start, bps, L, play, thru, out);
            continue;
        }
        live.pend[(size_t) w++] = p;
    }
    live.numPend = w;
    live.clock = end;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DungeonRogueProcessor();
}

juce::AudioProcessorEditor* DungeonRogueProcessor::createEditor()
{
    return new DungeonRogueEditor (*this);
}
