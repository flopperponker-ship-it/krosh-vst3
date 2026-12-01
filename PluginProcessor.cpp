#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

KroshAudioProcessor::KroshAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout KroshAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "crush", 1 },
        "Crush",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f),
        0.0f));
    return { params.begin(), params.end() };
}

bool KroshAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return out == layouts.getMainInputChannelSet();
}

void KroshAudioProcessor::prepareToPlay (double sampleRate, int)
{
    currentSampleRate = std::max (8000.0, sampleRate);
    holdCounter = { 0.0, 0.0 };
    heldSample  = { 0.0f, 0.0f };
    crushSmoothed.reset (currentSampleRate, 0.015);
    crushSmoothed.setCurrentAndTargetValue (apvts.getRawParameterValue ("crush")->load());
}

void KroshAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const float targetCrush = apvts.getRawParameterValue ("crush")->load();
    crushSmoothed.setTargetValue (targetCrush);

    const int numChannels = std::min (2, buffer.getNumChannels());
    const int numSamples  = buffer.getNumSamples();
    float rmsAccumulator  = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        const float amount = juce::jlimit (0.0f, 1.0f, crushSmoothed.getNextValue());

        const double bitCurve    = std::pow (static_cast<double> (amount), 0.72);
        const double bitDepth    = 24.0 * std::pow (1.5 / 24.0, bitCurve);
        const float  quantLevels = static_cast<float> (std::max (1.5, std::pow (2.0, bitDepth - 1.0)));

        const double rateCurve   = std::pow (static_cast<double> (amount), 1.35);
        const double effRate     = currentSampleRate * std::pow (1100.0 / currentSampleRate, rateCurve);
        const double holdSamples = std::max (1.0, currentSampleRate / effRate);

        const float drive      = 1.0f + std::pow (amount, 1.6f) * 2.4f;
        const float wetMix     = juce::jlimit (0.0f, 1.0f, amount / 0.12f);
        const float outputGain = 1.0f - amount * 0.22f;

        float dryMono = 0.0f;
        float wetMono = 0.0f;

        for (int ch = 0; ch < numChannels; ++ch)
        {
            float* data = buffer.getWritePointer (ch);
            const float in = data[i];
            float out = in;

            if (amount > 0.0001f)
            {
                holdCounter[ch] += 1.0;
                if (holdCounter[ch] >= holdSamples)
                {
                    holdCounter[ch] -= holdSamples;
                    const float driven = std::tanh (in * drive);
                    heldSample[ch] = std::round (driven * quantLevels) / quantLevels;
                }
                const float wet = heldSample[ch] * outputGain;
                out = juce::jlimit (-1.0f, 1.0f, in * (1.0f - wetMix) + wet * wetMix);
            }

            data[i] = out;
            dryMono += in;
            wetMono += out;
        }

        dryMono /= static_cast<float> (std::max (1, numChannels));
        wetMono /= static_cast<float> (std::max (1, numChannels));
        rmsAccumulator += wetMono * wetMono;

        const int idx = scopeWriteIndex.fetch_add (1, std::memory_order_relaxed) % scopeSize;
        dryScope[idx].store (dryMono, std::memory_order_relaxed);
        wetScope[idx].store (wetMono, std::memory_order_relaxed);
    }

    const float blockRms = std::sqrt (rmsAccumulator / static_cast<float> (std::max (1, numSamples)));
    currentRms.store (blockRms, std::memory_order_relaxed);
}

void KroshAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void KroshAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessorEditor* KroshAudioProcessor::createEditor()
{
    return new KroshAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new KroshAudioProcessor();
}
