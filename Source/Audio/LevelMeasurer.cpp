#include "Audio/LevelMeasurer.h"

void LevelMeasurer::prepareToPlay (int samplesPerBlock, double newSampleRate)
{
    sampleRate = newSampleRate;
    reset();
    source.prepareToPlay (samplesPerBlock, newSampleRate);
}

void LevelMeasurer::releaseResources()
{
    source.releaseResources();
    reset();   // no more sound comes, so the last levels would stay
}

void LevelMeasurer::reset() noexcept
{
    meanSquares.fill (0.0);
    samplesToHold.fill (0);

    for (size_t i = 0; i < numChannels; ++i)
        levels[i] = peaks[i] = 0.0f;
}

void LevelMeasurer::getNextAudioBlock (const juce::AudioSourceChannelInfo& info)
{
    source.getNextAudioBlock (info);

    if (info.buffer == nullptr || info.buffer->getNumChannels() == 0 || info.numSamples <= 0)
        return;

    const auto seconds = info.numSamples / sampleRate;
    const auto smoothing = 1.0 - std::exp (-seconds / 0.065);                    // 99 % of a change (in power) in 0.3 seconds
    const auto peakFall = juce::Decibels::decibelsToGain (-20.0 * seconds);     // 20 dB per second

    for (size_t i = 0; i < numChannels; ++i)
    {
        const auto channel = juce::jmin ((int) i, info.buffer->getNumChannels() - 1);
        const double rms = info.buffer->getRMSLevel (channel, info.startSample, info.numSamples);
        const auto highest = info.buffer->getMagnitude (channel, info.startSample, info.numSamples);

        meanSquares[i] += (rms * rms - meanSquares[i]) * smoothing;
        levels[i] = (float) std::sqrt (meanSquares[i]);

        if (highest >= peaks[i])
        {
            peaks[i] = highest;
            samplesToHold[i] = (int) sampleRate;
        }
        else if (samplesToHold[i] > 0)
        {
            samplesToHold[i] -= info.numSamples;
        }
        else
        {
            peaks[i] = juce::jmax (highest, peaks[i] * (float) peakFall);
        }
    }
}
