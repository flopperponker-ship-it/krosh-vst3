#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>

class KroshAudioProcessor : public juce::AudioProcessor
{
public:
    KroshAudioProcessor();
    ~KroshAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "KROSH"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    // Lock-free visual telemetry for animated editor
    static constexpr int scopeSize = 256;
    std::array<std::atomic<float>, scopeSize> dryScope {};
    std::array<std::atomic<float>, scopeSize> wetScope {};
    std::atomic<float> currentRms { 0.0f };
    std::atomic<int> scopeWriteIndex { 0 };

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    double currentSampleRate = 44100.0;
    std::array<double, 2> holdCounter { 0.0, 0.0 };
    std::array<float, 2> heldSample { 0.0f, 0.0f };
    juce::SmoothedValue<float> crushSmoothed;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KroshAudioProcessor)
};
