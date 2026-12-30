#pragma once

#include "Audio/Player.h"
#include "GUI/IconButton.h"
#include "GUI/LevelMeter.h"
#include "GUI/PlaylistView.h"
#include "Playlist.h"

//==============================================================================
// The window's contents: connects the player, the playlist, the controls and the sound card
class MainComponent : public juce::Component,
                      public juce::FileDragAndDropTarget,
                      private juce::Timer
{
public:
    MainComponent();
    ~MainComponent() override;

    // Adds files, and the audio files in folders and playlist files, to the playlist. Starts the first one if startPlaying
    // is true or nothing is loaded yet. Returns at once: the files appear when they have been found.
    void addFiles (const juce::StringArray& paths, bool startPlaying);

    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

    bool isInterestedInFileDrag (const juce::StringArray&) override    { return true; }
    void fileDragEnter (const juce::StringArray&, int, int) override;
    void fileDragExit (const juce::StringArray&) override;
    void filesDropped (const juce::StringArray& paths, int, int) override;

private:
    void timerCallback() override;

    void addFoundFiles (const juce::Array<juce::File>& files, bool startPlaying);
    void playTrack (int index, int skipDirection = 0);
    void trackOpened (std::unique_ptr<juce::AudioFormatReader> reader, int skipDirection);
    void cancelOpening();
    void playNext();
    void playPrevious();
    void togglePlay();
    void seekBy (double seconds);
    void removeTracks (const juce::SparseSet<int>& rows);
    void chooseFiles();
    void savePlaylist();
    void setDragHighlight (bool shouldShow);
    void updateControls();

    juce::AudioDeviceManager deviceManager;
    juce::AudioSourcePlayer sourcePlayer;
    Player player;
    Playlist playlist;

    juce::Label title, info, positionText, lengthText, volumeText;
    juce::Slider seekBar { juce::Slider::LinearHorizontal, juce::Slider::NoTextBox };
    juce::Slider volume  { juce::Slider::LinearHorizontal, juce::Slider::NoTextBox };
    IconButton previousButton { "Previous", IconButton::Icon::previous };
    IconButton playButton     { "Play / pause (Space)", IconButton::Icon::play };
    IconButton stopButton     { "Stop", IconButton::Icon::stop };
    IconButton nextButton     { "Next", IconButton::Icon::next };
    juce::TextButton addButton { "Add files..." }, saveButton { "Save..." };
    LevelMeter levelMeter { player.getLevels() };
    PlaylistView playlistView { playlist };
    juce::TooltipWindow tooltips { this };

    std::unique_ptr<juce::FileChooser> chooser;
    juce::File loadedFile;
    juce::String deviceError;
    bool isSeeking = false;
    bool dragHighlight = false;

    int numSearches = 0;            // searches for files that haven't finished
    juce::uint32 searchStart = 0;   // when the first of them started, in milliseconds

    bool isOpening = false;         // the current track is being opened, and will then play
    int openingNumber = 0;          // counts them, to recognise results that aren't wanted any more
    juce::uint32 openingStart = 0;  // in milliseconds

    // Last, so they stop before the members they use are deleted
    juce::ThreadPool fileSearch { 1 }, fileOpener { 1 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};
