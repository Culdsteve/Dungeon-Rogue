#pragma once
#include "PluginProcessor.h"

class ErbEditor : public juce::AudioProcessorEditor
{
public:
    explicit ErbEditor (ErbProcessor&);
    ~ErbEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    struct Impl;
    std::unique_ptr<Impl> impl;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ErbEditor)
};
