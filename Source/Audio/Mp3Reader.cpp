#include "Audio/Mp3Reader.h"

namespace
{
    // The four bytes at the start of every MP3 frame (layer III only)
    struct FrameHeader
    {
        explicit FrameHeader (juce::uint32 bits)
        {
            const auto version      = (bits >> 19) & 3;    // 0: MPEG 2.5, 2: MPEG 2, 3: MPEG 1
            const auto bitrateIndex = (bits >> 12) & 15;   // 0 (free format) isn't supported
            const auto rateIndex    = (bits >> 10) & 3;

            if ((bits >> 21) != 0x7ff || version == 1 || ((bits >> 17) & 3) != 1
                || bitrateIndex == 0 || bitrateIndex == 15 || rateIndex == 3)
                return;

            static constexpr int mpeg1Bitrates[] { 0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320 };
            static constexpr int mpeg2Bitrates[] { 0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160 };
            static constexpr int mpeg1Rates[]    { 44100, 48000, 32000 };

            const auto isMpeg1 = version == 3;
            const auto isMono = ((bits >> 6) & 3) == 3;
            const auto bitrate = 1000 * (isMpeg1 ? mpeg1Bitrates : mpeg2Bitrates)[bitrateIndex];

            sampleRate = mpeg1Rates[rateIndex] / (isMpeg1 ? 1 : version == 2 ? 2 : 4);
            samples = isMpeg1 ? 1152 : 576;
            size = samples / 8 * bitrate / sampleRate + (int) ((bits >> 9) & 1);
            infoOffset = 4 + (isMpeg1 ? (isMono ? 17 : 32) : (isMono ? 9 : 17));
        }

        bool isValid() const noexcept                               { return size > 0; }
        bool isSameKind (const FrameHeader& other) const noexcept   { return isValid() && sampleRate == other.sampleRate; }

        int sampleRate = 0, samples = 0;
        int size = 0;         // in bytes
        int infoOffset = 0;   // where a Xing/Info header is, if the frame has one
    };

    FrameHeader readHeader (juce::InputStream& in, juce::int64 position)
    {
        in.setPosition (position);
        return FrameHeader ((juce::uint32) in.readIntBigEndian());
    }

    juce::int64 getEndOfId3Tag (juce::InputStream& in)
    {
        juce::uint8 tag[10] {};

        if (in.read (tag, 10) != 10 || memcmp (tag, "ID3", 3) != 0)
            return 0;

        return 10 + ((tag[6] & 0x7f) << 21 | (tag[7] & 0x7f) << 14 | (tag[8] & 0x7f) << 7 | (tag[9] & 0x7f));
    }

    struct FrameCount { juce::int64 frames = 0; int samplesPerFrame = 0; };

    // From the Xing/Info header if there is one; otherwise by stepping through the whole file
    FrameCount countFrames (const juce::File& file, const std::function<bool()>& shouldStop)
    {
        juce::FileInputStream fileStream (file);

        if (! fileStream.openedOk())
            return {};

        juce::BufferedInputStream in (fileStream, 65536);
        const auto end = in.getTotalLength() - 4;
        auto position = getEndOfId3Tag (in);

        // The first frame: a header with another one right after it, not just bytes that look like one
        FrameHeader first (0);

        for (;; ++position)
        {
            if (position > end || shouldStop())
                return {};

            first = readHeader (in, position);

            if (first.isValid() && readHeader (in, position + first.size).isSameKind (first))
                break;
        }

        in.setPosition (position + first.infoOffset);
        const auto marker = (juce::uint32) in.readIntBigEndian();
        const auto flags = in.readIntBigEndian();
        const auto hasInfoFrame = marker == 0x58696e67 || marker == 0x496e666f;   // "Xing" or "Info"

        if (hasInfoFrame && (flags & 1) != 0)
            if (const auto frames = in.readIntBigEndian(); frames > 0)
                return { frames, first.samples };

        FrameCount count { hasInfoFrame ? -1 : 0, first.samples };   // the info frame itself has no sound

        while (position <= end)
        {
            if (shouldStop())
                return {};

            const auto header = readHeader (in, position);

            if (header.isSameKind (first))
            {
                ++count.frames;
                position += header.size;
            }
            else
            {
                ++position;   // damaged, or a tag at the end: look for the next frame
            }
        }

        return count;
    }
}

//==============================================================================
Mp3Reader::Mp3Reader (std::unique_ptr<juce::AudioFormatReader> juceReader, const juce::File& file,
                      const std::function<bool()>& shouldStop)
    : juce::AudioFormatReader (nullptr, juceReader->getFormatName()),
      source (std::move (juceReader))
{
    sampleRate            = source->sampleRate;
    bitsPerSample         = source->bitsPerSample;
    usesFloatingPointData = source->usesFloatingPointData;
    numChannels           = source->numChannels;
    lengthInSamples       = source->lengthInSamples;
    metadataValues        = source->metadataValues;

    if (const auto count = countFrames (file, shouldStop); count.frames > 0)
    {
        hasShortFrames = count.samplesPerFrame == 576;
        lengthInSamples = count.frames * count.samplesPerFrame;
    }
}

bool Mp3Reader::readSamples (int* const* destChannels, int numDestChannels, int startOffsetInDestBuffer,
                             juce::int64 startSampleInFile, int numSamples)
{
    clearSamplesBeyondAvailableLength (destChannels, numDestChannels, startOffsetInDestBuffer,
                                       startSampleInFile, numSamples, lengthInSamples);

    if (numSamples <= 0)
        return true;

    // To seek, JUCE's reader goes to a frame divisible by 4, at least one frame before the position it was asked for
    // (counting 1152 samples per frame), then decodes and skips the rest. So with short frames, ask for a position
    // that makes it pick 'frame', plus the samples that are really left from there.
    if (hasShortFrames && startSampleInFile != nextPosition)
    {
        const auto frame = juce::jmax ((juce::int64) 0, startSampleInFile / 576 - 2) / 4 * 4;
        sourceOffset = frame * 576;
    }

    nextPosition = startSampleInFile + numSamples;
    return source->readSamples (destChannels, numDestChannels, startOffsetInDestBuffer,
                                startSampleInFile + sourceOffset, numSamples);
}
