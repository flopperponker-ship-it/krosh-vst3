#pragma once

#include "PluginProcessor.h"

class KroshAudioProcessorEditor : public juce::AudioProcessorEditor,
                                  private juce::Timer
{
public:
    explicit KroshAudioProcessorEditor (KroshAudioProcessor&);
    ~KroshAudioProcessorEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    juce::Colour getAccentColour (float amount) const;

    KroshAudioProcessor& processorRef;
    juce::Slider crushSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> crushAttachment;

    float phase = 0.0f;
    float smoothRms = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KroshAudioProcessorEditor)
};
