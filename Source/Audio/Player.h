#pragma once

#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_formats/juce_audio_formats.h>

//==============================================================================
// Plays one audio file at a time. Doesn't open the sound card itself: whoever owns it pulls the sound
// from getAudioSource(). All methods are for the message thread.
class Player
{
public:
    Player();
    ~Player();

    juce::AudioSource& getAudioSource() noexcept    { return transport; }

    bool canOpen (const juce::File& file) const;    // by file extension only
    juce::String getWildcard() const                { return formatManager.getWildcardForAllFormats(); }

    // Opens a file, stopped at its start. Returns false if it can't be read; then nothing is loaded.
    bool load (const juce::File& file);
    bool isLoaded() const noexcept                  { return readerSource != nullptr; }

    void play();
    void pause();
    void stop();                                    // pause and go back to the start
    bool isPlaying() const noexcept                 { return transport.isPlaying(); }

    // True once each time a file has played to its end. Poll it regularly.
    bool checkFinished();

    double getLength() const noexcept               { return length; }   // seconds
    double getPosition() const;
    void setPosition (double seconds);

    void setVolume (float volume);                  // 0 to 1, evenly spread for the ear

private:
    juce::AudioFormatManager formatManager;
    juce::TimeSliceThread readAheadThread { "Polaris read-ahead" };   // decodes files, so the audio thread doesn't have to
    std::unique_ptr<juce::AudioFormatReaderSource> readerSource;
    juce::AudioTransportSource transport;
    double length = 0.0;
    bool wantsToPlay = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Player)
};
