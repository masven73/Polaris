#include "Audio/Player.h"
#include "Audio/Mp3Reader.h"

Player::Player()
{
    formatManager.registerBasicFormats();
    readAheadThread.startThread();
}

Player::~Player()
{
    transport.setSource (nullptr);
}

bool Player::canOpen (const juce::File& file) const
{
    return formatManager.findFormatForFileExtension (file.getFileExtension()) != nullptr;
}

std::unique_ptr<juce::AudioFormatReader> Player::open (const juce::File& file, const std::function<bool()>& shouldStop)
{
    std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (file));

    if (reader == nullptr || reader->sampleRate <= 0.0 || reader->lengthInSamples <= 0)
        return nullptr;

    if (file.hasFileExtension ("mp3"))
        reader = std::make_unique<Mp3Reader> (std::move (reader), file, shouldStop);

    if (shouldStop())
        return nullptr;

    return reader;
}

bool Player::load (std::unique_ptr<juce::AudioFormatReader> reader)
{
    unload();

    if (reader == nullptr)
        return false;

    const auto sampleRate = reader->sampleRate;
    length = (double) reader->lengthInSamples / sampleRate;
    readerSource = std::make_unique<juce::AudioFormatReaderSource> (reader.release(), true);
    transport.setSource (readerSource.get(), 65536, &readAheadThread, sampleRate);
    return true;
}

void Player::unload()
{
    pause();   // fades out, so changing track doesn't click
    transport.setSource (nullptr);
    readerSource.reset();
    length = 0.0;
}

void Player::play()
{
    if (! isLoaded())
        return;

    if (transport.hasStreamFinished())
        transport.setPosition (0.0);

    wantsToPlay = true;
    transport.start();
}

void Player::pause()
{
    wantsToPlay = false;
    transport.stop();
}

void Player::stop()
{
    pause();
    transport.setPosition (0.0);
}

bool Player::checkFinished()
{
    if (! wantsToPlay || transport.isPlaying())
        return false;

    // The transport stops by itself at the end of the file. If the position was moved back
    // just after that, carry on from there instead.
    if (! transport.hasStreamFinished())
    {
        transport.start();
        return false;
    }

    wantsToPlay = false;
    return true;
}

double Player::getPosition() const
{
    return juce::jlimit (0.0, length, transport.getCurrentPosition());
}

void Player::setPosition (double seconds)
{
    if (isLoaded())
        transport.setPosition (juce::jlimit (0.0, length, seconds));
}

void Player::setVolume (float volume)
{
    transport.setGain (volume * volume);
}
