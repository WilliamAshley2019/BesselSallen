// PluginEditor.cpp
#include "PluginEditor.h"

//==============================================================================
PluginEditor::PluginEditor(PluginProcessor& p)
    : AudioProcessorEditor(&p)
    , audioProcessor(p)
{
    // Set initial size (taller to accommodate trim control)
    setSize(200, 350);  // Made slightly taller for better spacing
    setResizable(true, true);
    setResizeLimits(150, 250, 300, 450);  // Better min/max limits

    // Set up custom LookAndFeel
    cutoffSlider.setLookAndFeel(&blackMetalLNF);
    resonanceSlider.setLookAndFeel(&blackMetalLNF);
    trimSlider.setLookAndFeel(&blackMetalSliderLNF);

    // Configure cutoff slider
    cutoffSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    cutoffSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    cutoffSlider.setRange(0.0, 100.0, 0.1);
    cutoffSlider.setDoubleClickReturnValue(true, 100.0);
    cutoffSlider.setScrollWheelEnabled(true);
    cutoffSlider.addListener(this);
    addAndMakeVisible(cutoffSlider);

    // Configure resonance slider
    resonanceSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    resonanceSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    resonanceSlider.setRange(0.0, 100.0, 0.1);
    resonanceSlider.setDoubleClickReturnValue(true, 0.0);
    resonanceSlider.setScrollWheelEnabled(true);
    resonanceSlider.addListener(this);
    addAndMakeVisible(resonanceSlider);

    // Configure trim slider (horizontal)
    trimSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    trimSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    trimSlider.setRange(0.0, 100.0, 0.1);
    trimSlider.setDoubleClickReturnValue(true, 50.0);
    trimSlider.setScrollWheelEnabled(true);
    trimSlider.addListener(this);
    addAndMakeVisible(trimSlider);

    // Attach sliders to processor parameters
    cutoffAttachment.reset(
        new juce::AudioProcessorValueTreeState::SliderAttachment(
            audioProcessor.parameters,
            "cutoff",
            cutoffSlider
        )
    );

    resonanceAttachment.reset(
        new juce::AudioProcessorValueTreeState::SliderAttachment(
            audioProcessor.parameters,
            "resonance",
            resonanceSlider
        )
    );

    trimAttachment.reset(
        new juce::AudioProcessorValueTreeState::SliderAttachment(
            audioProcessor.parameters,
            "trim",
            trimSlider
        )
    );

    // Configure title label
    titleLabel.setText("BESSEL-SALLEN-KEY", juce::dontSendNotification);
    titleLabel.setFont(juce::Font(20.0f, juce::Font::bold));
    titleLabel.setColour(juce::Label::textColourId, juce::Colour(220, 220, 220));
    titleLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(titleLabel);

    // Configure parameter labels
    cutoffLabel.setText("CUTOFF", juce::dontSendNotification);
    cutoffLabel.setFont(juce::Font(12.0f, juce::Font::bold));
    cutoffLabel.setColour(juce::Label::textColourId, juce::Colour(200, 200, 200));
    cutoffLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(cutoffLabel);

    resonanceLabel.setText("RESONANCE", juce::dontSendNotification);
    resonanceLabel.setFont(juce::Font(12.0f, juce::Font::bold));
    resonanceLabel.setColour(juce::Label::textColourId, juce::Colour(200, 200, 200));
    resonanceLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(resonanceLabel);

    trimLabel.setText("TRIM", juce::dontSendNotification);
    trimLabel.setFont(juce::Font(10.0f, juce::Font::bold));
    trimLabel.setColour(juce::Label::textColourId, juce::Colour(200, 200, 200));
    trimLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(trimLabel);

    // Configure LCD displays
    cutoffLcd.setLabel("CUTOFF");
    cutoffLcd.setValue("20.0 kHz BRIGHT");
    addAndMakeVisible(cutoffLcd);

    resonanceLcd.setLabel("RESO");
    resonanceLcd.setValue("0% SMOOTH");
    addAndMakeVisible(resonanceLcd);

    trimLcd.setValueText("0.0 dB FLAT");
    addAndMakeVisible(trimLcd);

    // Initial LCD updates
    updateCutoffDisplay();
    updateResonanceDisplay();
    updateTrimDisplay();
}

PluginEditor::~PluginEditor()
{
    cutoffSlider.setLookAndFeel(nullptr);
    resonanceSlider.setLookAndFeel(nullptr);
    trimSlider.setLookAndFeel(nullptr);
}

//==============================================================================
void PluginEditor::sliderValueChanged(juce::Slider* slider)
{
    if (slider == &cutoffSlider)
    {
        updateCutoffDisplay();
    }
    else if (slider == &resonanceSlider)
    {
        updateResonanceDisplay();
    }
    else if (slider == &trimSlider)
    {
        updateTrimDisplay();
    }
    repaint();
}

//==============================================================================
void PluginEditor::paint(juce::Graphics& g)
{
    // Fill background with dark gradient
    juce::ColourGradient grad(
        juce::Colour(20, 20, 25), 0.0f, 0.0f,
        juce::Colour(10, 10, 15), 0.0f, static_cast<float>(getHeight()),
        false
    );
    g.setGradientFill(grad);
    g.fillAll();

    // Draw subtle grid pattern
    g.setColour(juce::Colour(40, 40, 45));
    for (int x = 0; x < getWidth(); x += 20)
        g.drawLine(static_cast<float>(x), 0.0f, static_cast<float>(x), static_cast<float>(getHeight()), 0.5f);

    for (int y = 0; y < getHeight(); y += 20)
        g.drawLine(0.0f, static_cast<float>(y), static_cast<float>(getWidth()), static_cast<float>(y), 0.5f);

    // Draw border
    g.setColour(juce::Colour(50, 50, 55));
    g.drawRect(getLocalBounds(), 2);

    // Draw footer
    g.setColour(juce::Colour(100, 100, 105));
    g.setFont(10.0f);
    g.drawFittedText("36dB/oct Lowpass",
        getLocalBounds().removeFromBottom(25),
        juce::Justification::centred, 1);

    // Draw subtle glow around LCDs
    g.setColour(juce::Colour(150, 160, 130).withAlpha(0.3f));
    g.drawRoundedRectangle(cutoffLcd.getBounds().toFloat().expanded(2.0f), 3.0f, 1.0f);
    g.drawRoundedRectangle(resonanceLcd.getBounds().toFloat().expanded(2.0f), 3.0f, 1.0f);

    // Draw thin border around trim LCD
    g.drawRect(trimLcd.getBounds().toFloat().expanded(1.0f), 1.0f);
}

//==============================================================================
void PluginEditor::resized()
{
    auto bounds = getLocalBounds();
    const int footerHeight = 25;
    const int titleHeight = 25;

    // Title area
    titleLabel.setBounds(0, 5, getWidth(), titleHeight);

    // Trim control area (just below title)
    const int trimAreaY = titleLabel.getBottom() + 5;

    // Trim label
    trimLabel.setBounds(0, trimAreaY, getWidth(), 15);

    // Trim slider (horizontal)
    const int trimSliderHeight = 18;
    const int trimSliderWidth = juce::jmax(100, getWidth() - 40);
    const int trimSliderX = (getWidth() - trimSliderWidth) / 2;
    const int trimSliderY = trimLabel.getBottom() + 2;

    trimSlider.setBounds(trimSliderX, trimSliderY, trimSliderWidth, trimSliderHeight);

    // Trim LCD (thin, below slider)
    const int trimLcdHeight = 10;
    trimLcd.setBounds(trimSliderX, trimSliderY + trimSliderHeight + 2,
        trimSliderWidth, trimLcdHeight);

    // Calculate available space for knobs
    const int knobAreaTop = trimLcd.getBottom() + 10;
    const int knobAreaBottom = getHeight() - footerHeight;
    const int availableHeight = knobAreaBottom - knobAreaTop;

    // Determine layout based on width
    const bool useStackedLayout = (getWidth() < 200);

    // Calculate knob size
    const int minKnobSize = 40;
    const int maxKnobSize = 80;
    const int lcdHeight = 35;
    const int labelHeight = 15;
    const int spacingBetweenKnobs = 10;

    int knobSize;

    if (useStackedLayout)
    {
        // Stacked layout: calculate size based on available vertical space
        // Need space for: knob + label + LCD + spacing + knob + label + LCD
        const int requiredPerKnob = maxKnobSize + labelHeight + lcdHeight + 5;
        const int totalRequired = (requiredPerKnob * 2) + spacingBetweenKnobs;

        if (availableHeight < totalRequired)
        {
            // Scale down knob size to fit
            knobSize = (availableHeight - (labelHeight * 2) - (lcdHeight * 2) - spacingBetweenKnobs - 10) / 2;
        }
        else
        {
            knobSize = maxKnobSize;
        }

        knobSize = juce::jlimit(minKnobSize, maxKnobSize, knobSize);

        // Position elements vertically centered
        const int centerX = getWidth() / 2 - knobSize / 2;

        // Calculate total height needed
        const int totalHeight = (knobSize * 2) + (labelHeight * 2) + (lcdHeight * 2) + spacingBetweenKnobs + 10;
        const int startY = knobAreaTop + (availableHeight - totalHeight) / 2;

        // Cutoff section (top)
        int currentY = startY;
        cutoffSlider.setBounds(centerX, currentY, knobSize, knobSize);
        currentY += knobSize + 2;

        cutoffLabel.setBounds(centerX, currentY, knobSize, labelHeight);
        currentY += labelHeight + 3;

        const int lcdWidth = juce::jmax(80, knobSize);
        const int lcdX = centerX - (lcdWidth - knobSize) / 2;
        cutoffLcd.setBounds(lcdX, currentY, lcdWidth, lcdHeight);
        currentY += lcdHeight + spacingBetweenKnobs;

        // Resonance section (bottom)
        resonanceSlider.setBounds(centerX, currentY, knobSize, knobSize);
        currentY += knobSize + 2;

        resonanceLabel.setBounds(centerX, currentY, knobSize, labelHeight);
        currentY += labelHeight + 3;

        resonanceLcd.setBounds(lcdX, currentY, lcdWidth, lcdHeight);
    }
    else
    {
        // Side-by-side layout
        knobSize = juce::jmin(maxKnobSize,
            juce::jmax(minKnobSize,
                juce::jmin(availableHeight - labelHeight - lcdHeight - 20,
                    (getWidth() - 40) / 2)));

        knobSize = juce::jlimit(minKnobSize, maxKnobSize, knobSize);

        const int knobSpacing = 15;
        const int totalWidth = (2 * knobSize) + knobSpacing;
        const int startX = (getWidth() - totalWidth) / 2;

        // Calculate vertical centering
        const int sectionHeight = knobSize + labelHeight + lcdHeight + 8;
        const int startY = knobAreaTop + (availableHeight - sectionHeight) / 2;

        // Cutoff section (left)
        cutoffSlider.setBounds(startX, startY, knobSize, knobSize);
        cutoffLabel.setBounds(startX, startY + knobSize + 2, knobSize, labelHeight);

        const int lcdWidth = juce::jmax(80, knobSize);
        cutoffLcd.setBounds(startX - (lcdWidth - knobSize) / 2,
            startY + knobSize + labelHeight + 5,
            lcdWidth, lcdHeight);

        // Resonance section (right)
        const int resonanceX = startX + knobSize + knobSpacing;
        resonanceSlider.setBounds(resonanceX, startY, knobSize, knobSize);
        resonanceLabel.setBounds(resonanceX, startY + knobSize + 2, knobSize, labelHeight);
        resonanceLcd.setBounds(resonanceX - (lcdWidth - knobSize) / 2,
            startY + knobSize + labelHeight + 5,
            lcdWidth, lcdHeight);
    }
}