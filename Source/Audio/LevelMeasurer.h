#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <atomic>

//==============================================================================
// Passes on the sound of another source unchanged, and measures how loud it is.
// The levels are linear, so 1 is the loudest a sound card can play, and can be read on any thread.
class LevelMeasurer : public juce::AudioSource
{
public:
    static constexpr int numChannels = 2;   // left and right, which are the same if the sound is mono

    explicit LevelMeasurer (juce::AudioSource& sourceToMeasure)    : source (sourceToMeasure) {}

    // The average (RMS) level, as slow as a VU meter: it takes about 0.3 seconds to follow a change
    float getLevel (int channel) const noexcept    { return levels[(size_t) channel]; }

    // The highest sample. Stays for a second, then falls.
    float getPeak (int channel) const noexcept     { return peaks[(size_t) channel]; }

    void prepareToPlay (int samplesPerBlock, double newSampleRate) override;
    void releaseResources() override;
    void getNextAudioBlock (const juce::AudioSourceChannelInfo&) override;

private:
    void reset() noexcept;

    juce::AudioSource& source;
    double sampleRate = 44100.0;

    // Only used by the audio thread
    std::array<double, numChannels> meanSquares {};
    std::array<int, numChannels> samplesToHold {};

    std::array<std::atomic<float>, numChannels> levels {}, peaks {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LevelMeasurer)
};
