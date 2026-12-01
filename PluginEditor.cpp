#include "PluginEditor.h"
#include <cmath>

KroshAudioProcessorEditor::KroshAudioProcessorEditor (KroshAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    setSize (520, 420);

    crushSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    crushSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    crushSlider.setDoubleClickReturnValue (true, 0.0);
    addAndMakeVisible (crushSlider);

    crushAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processorRef.apvts, "crush", crushSlider);

    startTimerHz (60);
}

juce::Colour KroshAudioProcessorEditor::getAccentColour (float amount) const
{
    if (amount < 0.22f) return juce::Colour::fromRGB (226, 232, 240);
    if (amount < 0.55f) return juce::Colour::fromRGB (245, 158, 11);
    if (amount < 0.82f) return juce::Colour::fromRGB (249, 115, 22);
    return juce::Colour::fromRGB (239, 68, 68);
}

void KroshAudioProcessorEditor::timerCallback()
{
    const float rawRms = processorRef.currentRms.load (std::memory_order_relaxed);
    smoothRms = smoothRms * 0.82f + rawRms * 0.18f;
    phase += 0.04f + static_cast<float> (crushSlider.getValue()) * 0.08f;
    repaint();
}

void KroshAudioProcessorEditor::paint (juce::Graphics& g)
{
    const float amount = static_cast<float> (crushSlider.getValue());
    const auto accent  = getAccentColour (amount);

    // Anodized dark chassis with subtle heat tint as crush increases
    g.fillAll (juce::Colour::fromRGB (16, 18, 23));
    g.setColour (accent.withAlpha (0.04f + amount * 0.09f));
    g.fillRect (getLocalBounds());

    // Header
    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (20.0f, juce::Font::bold));
    g.drawText ("KROSH", 24, 18, 140, 26, juce::Justification::centredLeft);

    const double bitDepth = amount <= 0.0001f ? 24.0 : 24.0 * std::pow (1.5 / 24.0, std::pow (amount, 0.72));
    const double effRate  = 44.1 * std::pow (1.1 / 44.1, std::pow (amount, 1.35));

    g.setColour (accent);
    g.setFont (juce::FontOptions (13.0f, juce::Font::plain));
    g.drawText (juce::String (bitDepth, 1) + " bit  |  " + juce::String (effRate, 1) + " kHz  |  "
                    + juce::String (juce::roundToInt (amount * 100.0f)) + "%",
                180, 18, getWidth() - 204, 26, juce::Justification::centredRight);

    // Recessed oscilloscope & animated distortion display
    const auto displayBounds = juce::Rectangle<float> (24.0f, 58.0f, static_cast<float> (getWidth() - 48), 232.0f);
    g.setColour (juce::Colour::fromRGB (9, 10, 13));
    g.fillRoundedRectangle (displayBounds, 10.0f);
    g.setColour (accent.withAlpha (0.22f + amount * 0.35f));
    g.drawRoundedRectangle (displayBounds, 10.0f, 1.2f);

    // Dynamic coarse quantization grid
    const float cell = 8.0f + amount * 22.0f;
    g.setColour (accent.withAlpha (0.06f + amount * 0.08f));
    for (float x = displayBounds.getX() + cell; x < displayBounds.getRight(); x += cell)
        g.drawVerticalLine (static_cast<int> (x), displayBounds.getY() + 2.0f, displayBounds.getBottom() - 2.0f);
    for (float y = displayBounds.getY() + cell; y < displayBounds.getBottom(); y += cell)
        g.drawHorizontalLine (static_cast<int> (y), displayBounds.getX() + 2.0f, displayBounds.getRight() - 2.0f);

    // Quantized morphing core ring
    const auto center = displayBounds.getCentre();
    const float baseRadius = 46.0f + smoothRms * 34.0f;
    const int segments = std::max (6, static_cast<int> (64 - amount * 54));
    juce::Path ringPath;
    for (int i = 0; i <= segments; ++i)
    {
        const float angle = (static_cast<float> (i) / static_cast<float> (segments)) * juce::MathConstants<float>::twoPi;
        const float jitter = std::sin (angle * 5.0f + phase) * amount * (8.0f + smoothRms * 26.0f);
        float px = center.x + std::cos (angle) * (baseRadius + jitter);
        float py = center.y + std::sin (angle) * (baseRadius + jitter);
        if (amount > 0.25f)
        {
            const float snap = 2.0f + amount * 12.0f;
            px = std::round (px / snap) * snap;
            py = std::round (py / snap) * snap;
        }
        if (i == 0) ringPath.startNewSubPath (px, py);
        else ringPath.lineTo (px, py);
    }
    g.setColour (accent.withAlpha (0.35f));
    g.strokePath (ringPath, juce::PathStrokeType (1.5f + amount * 1.5f));

    // Live stepped waveform
    juce::Path dryPath, wetPath;
    const int startIdx = processorRef.scopeWriteIndex.load (std::memory_order_relaxed);
    for (int i = 0; i < KroshAudioProcessor::scopeSize; ++i)
    {
        const int idx = (startIdx + i) % KroshAudioProcessor::scopeSize;
        const float normX = static_cast<float> (i) / static_cast<float> (KroshAudioProcessor::scopeSize - 1);
        const float x = displayBounds.getX() + 12.0f + normX * (displayBounds.getWidth() - 24.0f);
        const float dryY = center.y - processorRef.dryScope[idx].load (std::memory_order_relaxed) * 78.0f;
        const float wetY = center.y - processorRef.wetScope[idx].load (std::memory_order_relaxed) * 78.0f;

        if (i == 0)
        {
            dryPath.startNewSubPath (x, dryY);
            wetPath.startNewSubPath (x, wetY);
        }
        else
        {
            dryPath.lineTo (x, dryY);
            wetPath.lineTo (x, wetY);
        }
    }

    g.setColour (juce::Colours::white.withAlpha (0.16f));
    g.strokePath (dryPath, juce::PathStrokeType (1.2f));

    // Chromatic glitch offset at high crush
    if (amount > 0.6f)
    {
        const float shift = (amount - 0.6f) * 10.0f;
        g.setColour (juce::Colour::fromRGB (239, 68, 68).withAlpha (0.45f));
        g.strokePath (wetPath, juce::PathStrokeType (2.0f), juce::AffineTransform::translation (shift, 0.0f));
    }

    g.setColour (accent);
    g.strokePath (wetPath, juce::PathStrokeType (2.2f));

    // Custom track under the 1 main slider
    const auto sb = crushSlider.getBounds().toFloat();
    const float trackY = sb.getCentreY();
    g.setColour (juce::Colour::fromRGB (34, 38, 48));
    g.fillRoundedRectangle (sb.getX(), trackY - 4.0f, sb.getWidth(), 8.0f, 4.0f);
    g.setColour (accent);
    g.fillRoundedRectangle (sb.getX(), trackY - 4.0f, sb.getWidth() * amount, 8.0f, 4.0f);
}

void KroshAudioProcessorEditor::resized()
{
    crushSlider.setBounds (28, 326, getWidth() - 56, 54);
}
