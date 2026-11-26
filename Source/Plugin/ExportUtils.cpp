#include "ExportUtils.h"
#include "MidiFile.h"
#include "Theme.h"

namespace drexport
{
static std::unique_ptr<juce::FileChooser> chooser;

void chooseFile (const juce::String& title, const juce::File& initial, const juce::String& pattern, bool save, std::function<void (juce::File)> cb)
{
    chooser = std::make_unique<juce::FileChooser> (title, initial, pattern);
    const int flags = save ? (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting)
                           : (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles);
    chooser->launchAsync (flags, [cb] (const juce::FileChooser& fc)
    {
        auto f = fc.getResult();
        if (f != juce::File()) cb (f);
    });
}

static void writeBytes (const juce::File& f, const std::vector<uint8_t>& data)
{
    f.replaceWithData (data.data(), data.size());
}

void exportLoopMidi (const dr::Loop& loop)
{
    auto initial = drui::userDir ("Exports").getChildFile (juce::File::createLegalFileName (juce::String (loop.name)) + ".mid");
    chooseFile ("Export MIDI", initial, "*.mid", true, [loop] (juce::File f)
    {
        writeBytes (f.withFileExtension ("mid"), dr::writeMidi (loop));
    });
}

std::vector<std::pair<dr::Loop, int>> patternBlocks (const dr::Pattern& p)
{
    std::vector<std::pair<dr::Loop, int>> blocks;
    for (auto& b : p.blocks)
    {
        dr::Loop l;
        if (dr::loopFromJson (b.loopJson, l)) blocks.push_back ({ l, juce::jmax (1, b.repeats) });
    }
    return blocks;
}

void exportPatternMidi (const dr::Pattern& p)
{
    auto initial = drui::userDir ("Exports").getChildFile (juce::File::createLegalFileName (juce::String (p.name)) + ".mid");
    chooseFile ("Export pattern MIDI", initial, "*.mid", true, [p] (juce::File f)
    {
        writeBytes (f.withFileExtension ("mid"), dr::writePatternMidi (patternBlocks (p)));
    });
}

//==============================================================================
namespace
{
struct AudioOptions { bool mp3 = true; int kbps = 256; int bits = 24; int repeats = 1; double tail = 4.0; };

class RenderJob : public juce::ThreadWithProgressWindow
{
public:
    RenderJob (std::function<dr::StereoBuffer (RenderJob&)> fn, juce::File out, AudioOptions o)
        : ThreadWithProgressWindow ("Rendering audio...", true, true), render (std::move (fn)), file (std::move (out)), opt (o) {}
    void run() override
    {
        auto buf = render (*this);
        if (threadShouldExit() || buf.size() == 0) { ok = false; return; }
        setStatusMessage ("Encoding...");
        ok = opt.mp3 ? dr::writeMp3 (file.getFullPathName().toStdString(), buf, opt.kbps)
                     : dr::writeWav (file.getFullPathName().toStdString(), buf, opt.bits);
    }
    void threadComplete (bool cancelled) override
    {
        if (! cancelled)
            juce::AlertWindow::showMessageBoxAsync (ok ? juce::MessageBoxIconType::InfoIcon : juce::MessageBoxIconType::WarningIcon,
                                                    ok ? "Export complete" : "Export failed", ok ? file.getFullPathName() : juce::String ("Could not write the file."));
        delete this;
    }
private:
    std::function<dr::StereoBuffer (RenderJob&)> render;
    juce::File file;
    AudioOptions opt;
    bool ok = false;
};

void askOptions (const juce::String& name, std::function<void (AudioOptions, juce::File)> then)
{
    auto* w = new juce::AlertWindow ("Export audio", "Choose format and render options", juce::MessageBoxIconType::NoIcon);
    w->addComboBox ("format", { "MP3 320 kbps", "MP3 256 kbps", "MP3 192 kbps", "MP3 128 kbps", "WAV 24-bit", "WAV 16-bit" }, "Format");
    w->getComboBoxComponent ("format")->setSelectedItemIndex (1);
    w->addComboBox ("repeats", { "1", "2", "3", "4" }, "Loop repeats");
    w->getComboBoxComponent ("repeats")->setSelectedItemIndex (0);
    w->addComboBox ("tail", { "No tail", "2 s reverb tail", "4 s reverb tail", "8 s reverb tail" }, "Tail");
    w->getComboBoxComponent ("tail")->setSelectedItemIndex (2);
    w->addButton ("Export", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    w->enterModalState (true, juce::ModalCallbackFunction::create ([w, name, then] (int r)
    {
        std::unique_ptr<juce::AlertWindow> owner (w);
        if (r != 1) return;
        AudioOptions o;
        const int f = w->getComboBoxComponent ("format")->getSelectedItemIndex();
        static const int kb[] = { 320, 256, 192, 128 };
        o.mp3 = f < 4;
        if (o.mp3) o.kbps = kb[f]; else o.bits = f == 4 ? 24 : 16;
        o.repeats = w->getComboBoxComponent ("repeats")->getSelectedItemIndex() + 1;
        static const double tails[] = { 0.0, 2.0, 4.0, 8.0 };
        o.tail = tails[w->getComboBoxComponent ("tail")->getSelectedItemIndex()];
        auto initial = drui::userDir ("Exports").getChildFile (juce::File::createLegalFileName (name) + (o.mp3 ? ".mp3" : ".wav"));
        chooseFile ("Export audio", initial, o.mp3 ? "*.mp3" : "*.wav", true, [o, then] (juce::File file)
        {
            then (o, file.withFileExtension (o.mp3 ? "mp3" : "wav"));
        });
    }), false);
}
} // namespace

void exportLoopAudio (DungeonRogueProcessor& proc, const dr::Loop& loop)
{
    askOptions (loop.name, [&proc, loop] (AudioOptions o, juce::File file)
    {
        const double sr = o.mp3 ? (proc.currentSampleRate() == 48000.0 ? 48000.0 : 44100.0) : proc.currentSampleRate();
        auto* job = new RenderJob ([&proc, loop, o, sr] (RenderJob& j)
        {
            return proc.renderOffline (loop, o.repeats, o.tail, sr, [&j] (float p) { j.setProgress (p); return ! j.threadShouldExit(); });
        }, file, o);
        job->launchThread();
    });
}

void exportPatternAudio (const dr::Pattern& p)
{
    askOptions (p.name, [p] (AudioOptions o, juce::File file)
    {
        auto* job = new RenderJob ([p, o] (RenderJob& j)
        {
            j.setProgress (-1.0);
            dr::RenderOptions ro;
            ro.repeats = o.repeats;
            ro.tailSeconds = o.tail;
            return dr::renderSequence (patternBlocks (p), ro);
        }, file, o);
        job->launchThread();
    });
}
} // namespace drexport
