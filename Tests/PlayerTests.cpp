#include "Audio/Mp3Reader.h"
#include "Audio/Player.h"

// Plays short sine files through the player, without a sound card, and measures what comes out
class PlayerTests : public juce::UnitTest
{
public:
    PlayerTests() : juce::UnitTest ("Player", "Player") {}

    void runTest() override
    {
        beginTest ("Write the test files");
        const auto folder = juce::File::createTempFile ("PolarisTests");
        folder.createDirectory();

        juce::WavAudioFormat wavFormat;
        juce::OggVorbisAudioFormat oggFormat;
        juce::OpusAudioFormat opusFormat;
        juce::FlacAudioFormat flacFormat;
        juce::AiffAudioFormat aiffFormat;
        const auto wav = folder.getChildFile ("tone.wav");
        const auto ogg = folder.getChildFile ("tone.ogg");
        const auto opus = folder.getChildFile ("tone.opus");
        const auto flac = folder.getChildFile ("tone.flac");
        const auto aiff = folder.getChildFile ("tone.aiff");
        writeTone (wavFormat, wav);
        writeTone (oggFormat, ogg);
        writeTone (opusFormat, opus);
        writeTone (flacFormat, flac);
        writeTone (aiffFormat, aiff);

        // MP3s can't be written by JUCE, so these are in the repository
        testFormat ("WAV", wav);
        testFormat ("Ogg Vorbis", ogg);
        testFormat ("Opus", opus);
        testFormat ("FLAC", flac);
        testFormat ("AIFF", aiff);
        testFormat ("MP3, constant bitrate", findTestData ("tone-cbr.mp3"));
        testFormat ("MP3, variable bitrate", findTestData ("tone-vbr.mp3"));
        testFormat ("MP3, 22 kHz", findTestData ("tone-22khz.mp3"));

        testSeeking ("tone-cbr.mp3", 1);
        testSeeking ("tone-vbr.mp3", 6);     // a pure tone in very small frames: the worst case
        testSeeking ("sweep-22khz.mp3", 1);   // a rising tone, so every place in the file sounds different

        beginTest ("Files that can't be played");
        {
            const auto broken = folder.getChildFile ("broken.mp3");
            broken.replaceWithText ("This is not an MP3 file");

            Player player;
            expect (! load (player, folder.getChildFile ("missing.wav")));
            expect (! load (player, broken));
            expect (! player.isLoaded());
            player.play();
            expect (! player.isPlaying());
            expect (! player.canOpen (folder.getChildFile ("text.txt")));
            expect (player.canOpen (folder.getChildFile ("SONG.MP3")));
        }

        beginTest ("Opening an MP3 can be stopped while its length is looked up");
        {
            Player player;
            int calls = 0;
            expect (player.open (findTestData ("tone-vbr.mp3"), [&calls] { return ++calls > 10; }) == nullptr);
            expect (calls < 15);   // it stopped there, and didn't read on
        }

        beginTest ("Volume");
        {
            Player player;
            player.getAudioSource().prepareToPlay (blockSize, outputRate);
            player.setVolume (0.5f);
            pull (player, 0.1);   // silence, as in the app: the very first block glides from full volume to the chosen one
            expect (load (player, wav));
            player.play();
            pull (player, 0.1);
            expectWithinAbsoluteError (pull (player, 0.3).peak, 0.125f, 0.01f);

            // The meter shows what is heard, so it follows the volume and pausing
            expectWithinAbsoluteError (player.getLevels().getPeak (1), 0.125f, 0.01f);
            expectWithinAbsoluteError (player.getLevels().getLevel (1), 0.125f / juce::MathConstants<float>::sqrt2, 0.01f);
            player.pause();
            pull (player, 1.0);
            expectWithinAbsoluteError (player.getLevels().getLevel (1), 0.0f, 0.001f);
        }

        folder.deleteRecursively();
    }

private:
    static constexpr int blockSize = 512;
    static constexpr double outputRate = 48000.0;   // not the files' 44100, so the rate conversion is tested too
    static constexpr double toneFrequency = 440.0, toneSeconds = 3.0;

    struct Measurement { double frequency; float peak; };

    static bool load (Player& player, const juce::File& file)
    {
        return player.load (player.open (file, [] { return false; }));
    }

    void testFormat (const juce::String& formatName, const juce::File& file)
    {
        beginTest (formatName);

        Player player;
        player.getAudioSource().prepareToPlay (blockSize, outputRate);
        player.setVolume (1.0f);

        expect (player.canOpen (file));
        expect (load (player, file), "Can't open " + file.getFullPathName());
        expectWithinAbsoluteError (player.getLength(), toneSeconds, 0.1);   // MP3 adds a little silence

        player.play();
        pull (player, 0.2);
        const auto sound = pull (player, 0.5);
        expectWithinAbsoluteError (sound.frequency, toneFrequency, 5.0);
        expectWithinAbsoluteError (sound.peak, 0.5f, 0.05f);
        expectWithinAbsoluteError (player.getPosition(), 0.7, 0.05);

        // Seek, then play to the end: it is reported once, at the right time
        player.setPosition (2.0);
        expectWithinAbsoluteError (player.getPosition(), 2.0, 0.01);
        pull (player, 0.1);
        expectWithinAbsoluteError (pull (player, 0.5).frequency, toneFrequency, 5.0);
        expect (! player.checkFinished());
        pull (player, 0.6);
        expect (! player.isPlaying());
        expect (player.checkFinished());
        expect (! player.checkFinished());

        // Play again starts from the beginning
        player.play();
        pull (player, 0.2);
        expect (player.isPlaying());
        expectWithinAbsoluteError (player.getPosition(), 0.2, 0.05);
    }

    // After a jump, the reader must give the same samples as when the file is read from the start. MP3 frames
    // borrow data from earlier ones, and JUCE's decoder skips the frames after a jump that it can't decode yet. So the
    // samples may come from a few frames (of 26 ms) later: usually one, more if the frames are very small.
    void testSeeking (const juce::String& fileName, int maxFramesLate)
    {
        beginTest ("MP3 seeking: " + fileName);

        juce::MP3AudioFormat format;
        const auto file = findTestData (fileName);
        Mp3Reader reader (std::unique_ptr<juce::AudioFormatReader> (format.createReaderFor (file.createInputStream().release(), true)), file);

        juce::AudioBuffer<float> all (1, (int) reader.lengthInSamples);
        reader.read (&all, 0, all.getNumSamples(), 0, true, false);

        constexpr int numSamples = 4000;
        juce::AudioBuffer<float> part (1, numSamples);

        for (auto start : { 44100, 10000, 10001, 27000, 300, 1200, 50000, 0 })
        {
            // In two reads, so that carrying on after a jump is tested as well
            reader.read (&part, 0, numSamples / 2, start, true, false);
            reader.read (&part, numSamples / 2, numSamples / 2, start + numSamples / 2, true, false);

            const auto getDifference = [&] (int shift)
            {
                float difference = 0.0f;

                for (int n = 0; n < numSamples; ++n)
                    difference = juce::jmax (difference, std::abs (part.getSample (0, n) - all.getSample (0, start + shift + n)));

                return difference;
            };

            const auto frameLength = reader.sampleRate > 24000.0 ? 1152 : 576;
            int framesLate = 0;

            while (framesLate <= maxFramesLate && getDifference (framesLate * frameLength) > 0.01f)
                ++framesLate;

            expect (framesLate <= maxFramesLate, "Jump to sample " + juce::String (start));
            logMessage ("Jump to sample " + juce::String (start) + ": " + juce::String (framesLate) + " frames late");
        }
    }

    static Measurement pull (Player& player, double seconds)
    {
        juce::AudioBuffer<float> block (2, blockSize);
        const auto numBlocks = juce::roundToInt (seconds * outputRate / blockSize);
        int crossings = 0;
        float peak = 0.0f, last = 0.0f;

        for (int i = 0; i < numBlocks; ++i)
        {
            juce::Thread::sleep (2);   // give the read-ahead thread time, as a sound card would
            player.getAudioSource().getNextAudioBlock (juce::AudioSourceChannelInfo (block));
            peak = juce::jmax (peak, block.getMagnitude (0, blockSize));

            for (int n = 0; n < blockSize; ++n)
            {
                const auto sample = block.getSample (1, n);   // right channel: the files are mono, both must sound
                crossings += last < 0.0f && sample >= 0.0f ? 1 : 0;
                last = sample;
            }
        }

        return { crossings / (numBlocks * blockSize / outputRate), peak };
    }

    void writeTone (juce::AudioFormat& format, const juce::File& file)
    {
        constexpr double rate = 44100.0;
        juce::AudioBuffer<float> tone (1, (int) (rate * toneSeconds));

        for (int n = 0; n < tone.getNumSamples(); ++n)
            tone.setSample (0, n, 0.5f * (float) std::sin (juce::MathConstants<double>::twoPi * toneFrequency * n / rate));

        std::unique_ptr<juce::OutputStream> stream = file.createOutputStream();
        const auto writer = format.createWriterFor (stream, juce::AudioFormatWriterOptions().withSampleRate (rate)
                                                                                            .withNumChannels (1)
                                                                                            .withBitsPerSample (16)
                                                                                            .withQualityOptionIndex (5));
        expect (writer != nullptr && writer->writeFromAudioSampleBuffer (tone, 0, tone.getNumSamples()));
    }

    // Tests\Data, found from the .exe's folder (bin\<Config>\Tests)
    static juce::File findTestData (const juce::String& name)
    {
        return juce::File::getSpecialLocation (juce::File::currentExecutableFile)
                   .getParentDirectory().getChildFile ("../../../Tests/Data").getChildFile (name);
    }
};

static PlayerTests playerTests;
