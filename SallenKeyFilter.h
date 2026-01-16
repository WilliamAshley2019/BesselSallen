// SallenKeyFilter.h - Gentler 4th Order Implementation
#pragma once

#include <JuceHeader.h>
#include <cmath>
#include <array>
#include <random>

class SallenKeyFilter
{
public:
    SallenKeyFilter() : random(static_cast<unsigned int>(std::time(nullptr)))
    {
        // Initialize component tolerances (simulates real analog components)
        for (int i = 0; i < 2; ++i)
        {
            // 2% component tolerance (tighter than before for more predictable response)
            componentTolerance[i] = 1.0f + (random.nextFloat() * 0.04f - 0.02f);
        }
    }

    void prepare(double sampleRate, int samplesPerBlock, int numChannels)
    {
        this->sampleRate = sampleRate;
        this->nyquist = sampleRate * 0.5;

        juce::dsp::ProcessSpec spec;
        spec.sampleRate = sampleRate;
        spec.maximumBlockSize = static_cast<juce::uint32>(samplesPerBlock);
        spec.numChannels = static_cast<juce::uint32>(numChannels);

        // Prepare 2 cascaded 2nd-order sections for 4th order (24dB/octave)
        for (int i = 0; i < 2; ++i)
        {
            filters[i].prepare(spec);
            filters[i].reset();
        }

        // Prepare subsonic filter
        subsonicFilter.prepare(spec);
        subsonicFilter.reset();

        // Initialize with full range
        updateCoefficients(20000.0f, 0.7071f);

        // Smoothing - slower for more analog feel
        cutoffSmoothed.reset(sampleRate, 0.008); // 8ms smoothing
        cutoffSmoothed.setCurrentAndTargetValue(20000.0f);
        resonanceSmoothed.reset(sampleRate, 0.015); // 15ms smoothing
        resonanceSmoothed.setCurrentAndTargetValue(0.7071f);

        currentCutoff = 20000.0f;
        currentResonance = 0.7071f;

        // Initialize subsonic filter (gentle high-pass at 20Hz)
        *subsonicFilter.state = *juce::dsp::IIR::Coefficients<float>::makeHighPass(
            sampleRate, 20.0f, 0.7071f
        );
    }

    void reset()
    {
        cutoffSmoothed.setCurrentAndTargetValue(20000.0f);
        resonanceSmoothed.setCurrentAndTargetValue(0.7071f);
        currentCutoff = 20000.0f;
        currentResonance = 0.7071f;

        for (int i = 0; i < 2; ++i)
        {
            filters[i].reset();
        }
        subsonicFilter.reset();
    }

    void setCutoff(float newCutoffPercent)
    {
        // Map 0-100% to 20Hz-20kHz with PARABOLIC curve for smoother response
        const float minFreq = 20.0f;
        const float maxFreq = 20000.0f;

        // Normalize to 0-1
        float normalized = newCutoffPercent / 100.0f;

        // Apply parabolic curve: makes the middle range less sensitive
        // This gives more resolution in the useful 200Hz-8kHz range
        normalized = normalized * normalized; // Square it for parabolic response

        // Map to frequency (logarithmic after parabolic)
        const float freqHz = minFreq * std::pow(maxFreq / minFreq, normalized);

        cutoffSmoothed.setTargetValue(juce::jlimit(minFreq, maxFreq, freqHz));
    }

    void setResonance(float newResonancePercent)
    {
        // Map 0-100% to Q values (0.5 to 1.5) - Much more conservative!
        // Real analog filters rarely go above Q=1.5 without self-oscillation
        const float qValue = 0.5f + (newResonancePercent / 100.0f) * 1.0f; // 0.5 to 1.5
        resonanceSmoothed.setTargetValue(juce::jlimit(0.5f, 1.5f, qValue));
    }

    void processBlock(juce::AudioBuffer<float>& buffer)
    {
        const float nextCutoff = cutoffSmoothed.getNextValue();
        const float nextResonance = resonanceSmoothed.getNextValue();

        // Update coefficients if changed (with larger threshold to reduce updates)
        if (std::abs(nextCutoff - currentCutoff) > 1.0f ||
            std::abs(nextResonance - currentResonance) > 0.01f)
        {
            updateCoefficients(nextCutoff, nextResonance);
        }

        // Process through filter stages
        auto block = juce::dsp::AudioBlock<float>(buffer);

        for (int i = 0; i < 2; ++i)
        {
            auto context = juce::dsp::ProcessContextReplacing<float>(block);
            filters[i].process(context);

            // Very gentle saturation only at high resonance
            if (nextResonance > 1.2f && i == 1) // Only on final stage
            {
                applyGentleSaturation(buffer, nextResonance);
            }
        }

        // Apply subsonic filter
        auto context = juce::dsp::ProcessContextReplacing<float>(block);
        subsonicFilter.process(context);
    }

private:
    void updateCoefficients(float cutoffHz, float Q)
    {
        // Clamp to safe range
        cutoffHz = juce::jlimit(20.0f, static_cast<float>(nyquist * 0.95f), cutoffHz);
        Q = juce::jlimit(0.5f, 1.5f, Q);

        // === 4TH-ORDER LINKWITZ-RILEY INSPIRED DESIGN ===
        // This is gentler than Butterworth and provides smooth crossover
        // Q values for Linkwitz-Riley 4th order: both stages at Q=0.7071 (Butterworth)
        // Then we scale slightly based on resonance control

        std::array<float, 2> baseQs = { 0.7071f, 0.7071f }; // Both stages equal

        // Gentle Q scaling - much less aggressive
        const float qScale = 0.8f + (Q - 0.7071f) * 0.6f; // Subtle scaling

        std::array<float, 2> stageQs;
        stageQs[0] = baseQs[0] * qScale * componentTolerance[0];
        stageQs[1] = baseQs[1] * qScale * componentTolerance[1];

        // Tighter safety limits
        stageQs[0] = juce::jlimit(0.5f, 1.0f, stageQs[0]);
        stageQs[1] = juce::jlimit(0.5f, 1.2f, stageQs[1]);

        // Calculate coefficients using standard JUCE biquad
        for (int stage = 0; stage < 2; ++stage)
        {
            // Use JUCE's built-in low-pass for accuracy
            auto coeffs = juce::dsp::IIR::Coefficients<float>::makeLowPass(
                sampleRate,
                cutoffHz,
                stageQs[stage]
            );

            *filters[stage].state = *coeffs;
        }

        currentCutoff = cutoffHz;
        currentResonance = Q;
    }

    void applyGentleSaturation(juce::AudioBuffer<float>& buffer, float resonance)
    {
        const int numChannels = buffer.getNumChannels();
        const int numSamples = buffer.getNumSamples();

        // Very subtle saturation amount based on resonance
        const float amount = 1.0f + (resonance - 1.2f) * 0.3f; // Gentle scaling

        for (int channel = 0; channel < numChannels; ++channel)
        {
            auto* samples = buffer.getWritePointer(channel);

            for (int sample = 0; sample < numSamples; ++sample)
            {
                // Extremely gentle soft clipping
                const float x = samples[sample] * amount;
                samples[sample] = std::tanh(x * 0.5f) * 2.0f / amount;
            }
        }
    }

private:
    // 2 cascaded 2nd-order filters for 4th order (24dB/octave)
    std::array<juce::dsp::ProcessorDuplicator<
        juce::dsp::IIR::Filter<float>,
        juce::dsp::IIR::Coefficients<float>
    >, 2> filters;

    // Subsonic filter
    juce::dsp::ProcessorDuplicator<
        juce::dsp::IIR::Filter<float>,
        juce::dsp::IIR::Coefficients<float>
    > subsonicFilter;

    // Smoothing
    juce::SmoothedValue<float> cutoffSmoothed{ 20000.0f };
    juce::SmoothedValue<float> resonanceSmoothed{ 0.7071f };

    // Analog character
    std::array<float, 2> componentTolerance = { 1.0f, 1.0f };
    juce::Random random;

    // State
    float currentCutoff = 20000.0f;
    float currentResonance = 0.7071f;
    double sampleRate = 44100.0;
    double nyquist = 22050.0;
};