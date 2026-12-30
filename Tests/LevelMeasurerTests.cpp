#include "Audio/LevelMeasurer.h"

// Measures square waves, whose average level and peak are the same
class LevelMeasurerTests : public juce::UnitTest
{
public:
    LevelMeasurerTests() : juce::UnitTest ("Level measurer", "LevelMeasurer") {}

    void runTest() override
    {
        SquareWave wave;
        LevelMeasurer measurer (wave);
        measurer.prepareToPlay (blockSize, 48000.0);

        beginTest ("Left and right, and the sound is unchanged");
        wave.left = 0.5f;
        wave.right = 0.25f;
        const auto block = pull (measurer, 1.0, 2);
        expectEquals (block.getSample (0, 0), 0.5f);
        expectEquals (block.getSample (1, 1), -0.25f);
        expectEquals (block.getSample (0, blockSize), 0.0f);   // after the part that was asked for
        expectLevels (measurer, 0, 0.5f, 0.5f);
        expectLevels (measurer, 1, 0.25f, 0.25f);

        beginTest ("The level falls at once, the peak after a second");
        wave.left = wave.right = 0.0f;
        pull (measurer, 0.5, 2);
        expectLevels (measurer, 0, 0.0f, 0.5f);
        pull (measurer, 1.5, 2);   // one second of these falling, by 20 dB
        expectLevels (measurer, 0, 0.0f, 0.05f);

        beginTest ("Mono shows the same on both sides");
        wave.left = 0.5f;
        pull (measurer, 1.0, 1);
        expectLevels (measurer, 0, 0.5f, 0.5f);
        expectLevels (measurer, 1, 0.5f, 0.5f);

        beginTest ("Nothing is left when the sound card stops");
        measurer.releaseResources();
        expectLevels (measurer, 0, 0.0f, 0.0f);
        expectLevels (measurer, 1, 0.0f, 0.0f);
    }

private:
    static constexpr int blockSize = 480;

    struct SquareWave : public juce::AudioSource
    {
        void prepareToPlay (int, double) override {}
        void releaseResources() override {}

        void getNextAudioBlock (const juce::AudioSourceChannelInfo& info) override
        {
            for (int channel = 0; channel < info.buffer->getNumChannels(); ++channel)
                for (int n = 0; n < info.numSamples; ++n)
                    info.buffer->setSample (channel, info.startSample + n, (channel == 0 ? left : right) * (n % 2 == 0 ? 1.0f : -1.0f));
        }

        float left = 0.0f, right = 0.0f;
    };

    static juce::AudioBuffer<float> pull (LevelMeasurer& measurer, double seconds, int numChannels)
    {
        juce::AudioBuffer<float> block (numChannels, blockSize * 2);
        block.clear();

        for (int i = 0; i < juce::roundToInt (seconds * 48000.0 / blockSize); ++i)
            measurer.getNextAudioBlock (juce::AudioSourceChannelInfo (&block, 0, blockSize));

        return block;
    }

    void expectLevels (const LevelMeasurer& measurer, int channel, float level, float peak)
    {
        expectWithinAbsoluteError (measurer.getLevel (channel), level, 0.02f);
        expectWithinAbsoluteError (measurer.getPeak (channel), peak, 0.01f);
    }
};

static LevelMeasurerTests levelMeasurerTests;
