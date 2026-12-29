#pragma once

#include <juce_audio_formats/juce_audio_formats.h>

//==============================================================================
// Wraps JUCE's MP3 reader and corrects two things in it:
//  - the length: without a Xing/Info header, JUCE guesses it from the size of the first frame, which cuts off
//    or lengthens files with variable bitrate. Here the frames are counted instead.
//  - low sample rates (24 kHz and below): their frames have 576 samples, but JUCE calculates with 1152 for all,
//    so the length is doubled and seeking ends up in the wrong place.
// Not corrected: after a jump, JUCE skips the frames it can't decode yet, so the sound is usually one frame (26 ms) late.
class Mp3Reader : public juce::AudioFormatReader
{
public:
    // Without a Xing/Info header this reads the whole file, unless shouldStop returns true: then the length is wrong
    Mp3Reader (std::unique_ptr<juce::AudioFormatReader> juceReader, const juce::File& file,
               const std::function<bool()>& shouldStop = [] { return false; });

    bool readSamples (int* const* destChannels, int numDestChannels, int startOffsetInDestBuffer,
                      juce::int64 startSampleInFile, int numSamples) override;

private:
    std::unique_ptr<juce::AudioFormatReader> source;
    bool hasShortFrames = false;
    juce::int64 nextPosition = 0;   // where the next read starts if nothing was skipped
    juce::int64 sourceOffset = 0;   // the source's position minus the real one

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Mp3Reader)
};
