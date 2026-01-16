// PluginEditor.h
#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "BlackMetalKnobLNF.h"
#include "BlackMetalSliderLNF.h"
#include "ThinBlockLcdDisplay.h"

//==============================================================================
// Small LCD Display (Per-Parameter Value)
//==============================================================================
class SmallLcdDisplay final : public juce::Component
{
public:
    SmallLcdDisplay() { setSize(100, 35); }  // Height increased from 40 to 35

    void paint(juce::Graphics& g) override {
        // LCD background
        g.fillAll(juce::Colour(120, 140, 100));
        g.setColour(juce::Colour(60, 70, 50));
        g.drawRect(getLocalBounds(), 2);

        // Label text (top line)
        g.setColour(juce::Colour(20, 25, 15));
        g.setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 10.0f, juce::Font::bold));
        g.drawText(label, 2, 2, getWidth() - 4, 14, juce::Justification::centred, false);

        // Value text (bottom line)
        g.setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 11.0f, juce::Font::plain));
        g.drawText(valueText, 2, 16, getWidth() - 4, 16, juce::Justification::centred, false);
    }

    void setLabel(const juce::String& text) { label = text; repaint(); }
    void setValue(const juce::String& text) { if (valueText != text) { valueText = text; repaint(); } }

private:
    juce::String label;
    juce::String valueText;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SmallLcdDisplay)
};

//==============================================================================
// Main Plugin Editor
//==============================================================================
class PluginEditor : public juce::AudioProcessorEditor,
    public juce::Slider::Listener
{
public:
    explicit PluginEditor(PluginProcessor&);
    ~PluginEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

    // Slider listener callback
    void sliderValueChanged(juce::Slider* slider) override;

private:
    PluginProcessor& audioProcessor;

    // GUI Components
    juce::Slider cutoffSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> cutoffAttachment;

    juce::Slider resonanceSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> resonanceAttachment;

    juce::Slider trimSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> trimAttachment;

    juce::Label titleLabel;
    juce::Label cutoffLabel;
    juce::Label resonanceLabel;
    juce::Label trimLabel;
    SmallLcdDisplay cutoffLcd;
    SmallLcdDisplay resonanceLcd;
    ThinBlockLcdDisplay trimLcd;

    // Custom LookAndFeel
    BlackMetalKnobLNF blackMetalLNF;
    BlackMetalSliderLNF blackMetalSliderLNF;

    // Helper to update LCD displays
    void updateCutoffDisplay()
    {
        const float value = cutoffSlider.getValue();

        // Map 0-100% to Hz
        const float minFreq = 20.0f;
        const float maxFreq = 20000.0f;
        const float normalized = value / 100.0f;
        const float freqHz = minFreq * std::pow(maxFreq / minFreq, normalized);

        // Create formatted string showing frequency
        juce::String valueStr;
        if (freqHz < 1000.0f)
            valueStr << juce::String(freqHz, 0) << " Hz";
        else
            valueStr << juce::String(freqHz / 1000.0f, 1) << " kHz";

        // Determine filter character based on frequency
        juce::String labelStr;
        if (freqHz < 500.0f)
            labelStr = "SUB";
        else if (freqHz < 2000.0f)
            labelStr = "DARK";
        else if (freqHz < 8000.0f)
            labelStr = "WARM";
        else
            labelStr = "BRIGHT";

        // Update LCD
        cutoffLcd.setValue(valueStr + " " + labelStr);
    }

    void updateResonanceDisplay()
    {
        const float value = resonanceSlider.getValue();
        juce::String valueStr = juce::String(value, 0) + "%";

        juce::String labelStr;
        if (value < 25.0f)
            labelStr = "FLAT";
        else if (value < 50.0f)
            labelStr = "WARM";
        else if (value < 75.0f)
            labelStr = "PEAK";
        else
            labelStr = "SHARP";

        // Update LCD
        resonanceLcd.setValue(valueStr + " " + labelStr);
    }

    void updateTrimDisplay()
    {
        const float value = trimSlider.getValue();

        // Convert to dB: 0% = -6dB, 50% = 0dB, 100% = +6dB
        const float trimDB = (value - 50.0f) * 0.12f;

        juce::String valueStr;
        if (trimDB >= 0.0f)
            valueStr << "+" << juce::String(trimDB, 1) << " dB";
        else
            valueStr << juce::String(trimDB, 1) << " dB";

        juce::String labelStr;
        if (value < 40.0f)
            labelStr = "CUT";
        else if (value < 48.0f)
            labelStr = "TRIM";
        else if (value < 52.0f)
            labelStr = "UNITY";
        else if (value < 60.0f)
            labelStr = "PUSH";
        else
            labelStr = "BOOST";

        // Update thin LCD block display (0-100% range to 0-1)
        const float normalizedValue = value / 100.0f;
        trimLcd.setValue(normalizedValue);
        trimLcd.setValueText(valueStr + " " + labelStr);
    }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PluginEditor)
};