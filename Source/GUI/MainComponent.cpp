#include "GUI/MainComponent.h"
#include "GUI/DarkLookAndFeel.h"
#include "FileSearch.h"
#include "PlaylistFile.h"

namespace
{
    // 65 -> "1:05", 3665 -> "1:01:05"
    juce::String toTimeText (double seconds)
    {
        const auto total = (int) seconds;
        const auto hours = total / 3600, minutes = total / 60 % 60;
        const auto secondsText = juce::String (total % 60).paddedLeft ('0', 2);

        return hours > 0 ? juce::String (hours) + ":" + juce::String (minutes).paddedLeft ('0', 2) + ":" + secondsText
                         : juce::String (minutes) + ":" + secondsText;
    }

    void showSaveError (const juce::String& message)
    {
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "The playlist wasn't saved", message);
    }
}

MainComponent::MainComponent()
{
    title.setFont (juce::Font (juce::FontOptions (20.0f)));
    info.setFont (juce::Font (juce::FontOptions (13.0f)));
    info.setColour (juce::Label::textColourId, Theme::dimText);
    title.setMinimumHorizontalScale (1.0f);   // shorten long names with "..." instead of squeezing them
    info.setMinimumHorizontalScale (1.0f);

    positionText.setJustificationType (juce::Justification::centredLeft);
    lengthText.setJustificationType (juce::Justification::centredRight);
    volumeText.setText ("Volume", juce::dontSendNotification);
    volumeText.setJustificationType (juce::Justification::centredRight);

    for (auto* label : { &positionText, &lengthText, &volumeText })
    {
        label->setFont (juce::Font (juce::FontOptions (13.0f)));
        label->setColour (juce::Label::textColourId, Theme::dimText);
    }

    // The seek bar moves the playing position when it is let go, not on the way
    seekBar.setScrollWheelEnabled (false);
    seekBar.onDragStart = [this] { isSeeking = true; };
    seekBar.onDragEnd = [this]
    {
        isSeeking = false;
        player.setPosition (seekBar.getValue());
        updateControls();
    };

    volume.setRange (0.0, 1.0);
    volume.onValueChange = [this] { player.setVolume ((float) volume.getValue()); };
    volume.setValue (0.8, juce::sendNotificationSync);

    seekBar.setWantsKeyboardFocus (false);
    volume.setWantsKeyboardFocus (false);
    addButton.setWantsKeyboardFocus (false);
    saveButton.setWantsKeyboardFocus (false);
    saveButton.setTooltip ("Save the list as a playlist (Ctrl+S)");

    previousButton.onClick = [this] { playPrevious(); };
    playButton.onClick     = [this] { togglePlay(); };
    stopButton.onClick     = [this] { cancelOpening(); player.stop(); updateControls(); };
    nextButton.onClick     = [this] { playNext(); };
    addButton.onClick      = [this] { chooseFiles(); };
    saveButton.onClick     = [this] { savePlaylist(); };

    playlistView.onPlay   = [this] (int row) { playTrack (row); };
    playlistView.onRemove = [this] (const juce::SparseSet<int>& rows) { removeTracks (rows); };

    for (auto* child : std::initializer_list<juce::Component*> { &title, &info, &positionText, &seekBar, &lengthText,
                                                                 &previousButton, &playButton, &stopButton, &nextButton,
                                                                 &volumeText, &volume, &addButton, &saveButton, &levelMeter, &playlistView })
        addAndMakeVisible (child);

    setWantsKeyboardFocus (true);
    setSize (600, 536);

    deviceError = deviceManager.initialiseWithDefaultDevices (0, 2);
    sourcePlayer.setSource (&player.getAudioSource());
    deviceManager.addAudioCallback (&sourcePlayer);

    updateControls();
    startTimerHz (30);
}

MainComponent::~MainComponent()
{
    stopTimer();
    deviceManager.removeAudioCallback (&sourcePlayer);
    sourcePlayer.setSource (nullptr);
}

//==============================================================================
// The files are looked up in the background, since folders can be large or on a slow drive. One at a time,
// so they end up in the list in the order they were added.
void MainComponent::addFiles (const juce::StringArray& paths, bool startPlaying)
{
    if (numSearches++ == 0)
        searchStart = juce::Time::getMillisecondCounter();

    fileSearch.addJob ([this, paths, startPlaying, safeThis = juce::Component::SafePointer<MainComponent> (this)]
    {
        const auto* job = juce::ThreadPoolJob::getCurrentThreadPoolJob();
        const auto files = findFiles (paths, [this] (const juce::File& f) { return player.canOpen (f); },
                                             [job] { return job->shouldExit(); });

        juce::MessageManager::callAsync ([safeThis, files, startPlaying]
        {
            if (safeThis != nullptr)
                safeThis->addFoundFiles (files, startPlaying);
        });
    });
}

void MainComponent::addFoundFiles (const juce::Array<juce::File>& files, bool startPlaying)
{
    --numSearches;

    const auto firstNew = playlist.size();
    playlist.add (files);
    playlistView.refresh();

    if (! files.isEmpty() && (startPlaying || ! (player.isLoaded() || isOpening)))
        playTrack (firstNew);

    updateControls();
}

// Opens the track in the background, since that can take a while for MP3s and on slow drives, then plays it.
// If it can't be opened, the next one (skipDirection 1) or previous one (-1) is tried.
void MainComponent::playTrack (int index, int skipDirection)
{
    if (! playlist.isValidIndex (index))
        return;

    cancelOpening();
    player.unload();
    playlist.setCurrent (index);
    loadedFile = playlist.getTrack (index).file;
    isOpening = true;
    openingStart = juce::Time::getMillisecondCounter();

    fileOpener.addJob ([this, file = loadedFile, number = openingNumber, skipDirection,
                        safeThis = juce::Component::SafePointer<MainComponent> (this)]
    {
        const auto* job = juce::ThreadPoolJob::getCurrentThreadPoolJob();

        // Shared, since a message must be copyable
        const auto reader = std::make_shared<std::unique_ptr<juce::AudioFormatReader>> (
            player.open (file, [job] { return job->shouldExit(); }));

        juce::MessageManager::callAsync ([safeThis, reader, number, skipDirection]
        {
            if (safeThis != nullptr && safeThis->openingNumber == number)
                safeThis->trackOpened (std::move (*reader), skipDirection);
        });
    });

    playlistView.refresh();
    playlistView.showRow (index);
    updateControls();
}

void MainComponent::trackOpened (std::unique_ptr<juce::AudioFormatReader> reader, int skipDirection)
{
    isOpening = false;

    const auto isLoaded = player.load (std::move (reader));
    playlist.setFailed (playlist.getCurrent(), ! isLoaded);   // still the same track: removing it cancels the opening
    playlistView.refresh();

    if (isLoaded)
        player.play();
    else if (skipDirection > 0)
        playNext();
    else if (skipDirection < 0)
        playPrevious();

    updateControls();
}

void MainComponent::cancelOpening()
{
    isOpening = false;
    ++openingNumber;
    fileOpener.removeAllJobs (true, 0);   // without waiting for the one that is running
}

void MainComponent::playNext()
{
    playTrack (playlist.getNext(), 1);
}

// Goes to the start of the track first, like most players, if it has played for a while
void MainComponent::playPrevious()
{
    if (player.getPosition() > 3.0 || playlist.getPrevious() < 0)
        player.setPosition (0.0);
    else
        playTrack (playlist.getPrevious(), -1);

    updateControls();
}

void MainComponent::togglePlay()
{
    const auto current = playlist.getCurrent();

    if (isOpening)
        cancelOpening();
    else if (player.isPlaying())
        player.pause();
    else if (player.isLoaded())
        player.play();
    else if (current >= 0 && ! playlist.getTrack (current).failed)
        playTrack (current);   // opening it was cancelled
    else
        playTrack (juce::jmax (0, playlistView.getSelectedRow()));

    updateControls();
}

void MainComponent::seekBy (double seconds)
{
    player.setPosition (player.getPosition() + seconds);
    updateControls();
}

// A track that is playing carries on when it is removed from the list
void MainComponent::removeTracks (const juce::SparseSet<int>& rows)
{
    const auto toRemove = rows;   // clearing the selection may change the original
    playlistView.clearSelection();
    playlist.remove (toRemove);

    if (isOpening && playlist.getCurrent() < 0)
        cancelOpening();

    playlistView.refresh();
    updateControls();
}

void MainComponent::chooseFiles()
{
    chooser = std::make_unique<juce::FileChooser> ("Add audio files or playlists", juce::File::getSpecialLocation (juce::File::userMusicDirectory),
                                                   player.getWildcard() + ";" + PlaylistFile::wildcard);

    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::canSelectMultipleItems,
                          [this] (const juce::FileChooser& fc)
                          {
                              juce::StringArray paths;

                              for (const auto& file : fc.getResults())
                                  paths.add (file.getFullPathName());

                              addFiles (paths, false);
                          });
}

void MainComponent::savePlaylist()
{
    if (playlist.size() == 0)
        return;

    // The dialog adds the extension of this name to the one that is typed
    chooser = std::make_unique<juce::FileChooser> ("Save playlist", juce::File::getSpecialLocation (juce::File::userMusicDirectory)
                                                                        .getChildFile ("Playlist.m3u8"),
                                                   PlaylistFile::wildcard);

    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
                          [this] (const juce::FileChooser& fc)
                          {
                              const auto file = fc.getResult();

                              if (file == juce::File())
                                  return;

                              juce::Array<juce::File> tracks;

                              for (int i = 0; i < playlist.size(); ++i)
                                  tracks.add (playlist.getTrack (i).file);

                              if (! PlaylistFile::isPlaylist (file))
                                  showSaveError (file.getFileName() + " isn't a playlist name: it must end with .m3u8 or .m3u.");
                              else if (! PlaylistFile::write (file, tracks))
                                  showSaveError ("Couldn't write " + file.getFullPathName());
                          });
}

//==============================================================================
void MainComponent::timerCallback()
{
    if (player.checkFinished())
    {
        if (playlist.getNext() >= 0)
            playNext();
        else
            player.stop();
    }

    levelMeter.refresh();
    updateControls();
}

// Shows the player's state. Labels, sliders and buttons only repaint when something has changed.
void MainComponent::updateControls()
{
    // Tracks usually open at once: then keep showing the old one until the new one is there, without a flicker
    if (isOpening && juce::Time::getMillisecondCounter() - openingStart < 300)
        return;

    const auto isLoaded = player.isLoaded();
    const auto length = player.getLength();

    seekBar.setEnabled (isLoaded);
    seekBar.setRange (0.0, isLoaded ? length : 1.0);

    if (! isSeeking)
        seekBar.setValue (player.getPosition(), juce::dontSendNotification);

    positionText.setText (toTimeText (seekBar.getValue()), juce::dontSendNotification);
    lengthText.setText (toTimeText (length), juce::dontSendNotification);

    // Not for short searches, where it would only flicker
    const auto showSearch = numSearches > 0 && juce::Time::getMillisecondCounter() - searchStart > 300;

    title.setText (isLoaded || isOpening ? loadedFile.getFileNameWithoutExtension() : juce::String ("Polaris"), juce::dontSendNotification);
    info.setText (deviceError.isNotEmpty() ? "No sound: " + deviceError
                                           : showSearch ? juce::String ("Looking for audio files...")
                                           : isOpening ? juce::String ("Opening...")
                                           : isLoaded ? loadedFile.getParentDirectory().getFullPathName()
                                                      : juce::String ("Nothing playing"),
                  juce::dontSendNotification);

    playButton.setIcon (player.isPlaying() || isOpening ? IconButton::Icon::pause : IconButton::Icon::play);
    playButton.setEnabled (isLoaded || playlist.size() > 0);
    stopButton.setEnabled (isLoaded || isOpening);
    previousButton.setEnabled (isLoaded || playlist.getPrevious() >= 0);
    nextButton.setEnabled (playlist.getNext() >= 0);
    saveButton.setEnabled (playlist.size() > 0);
}

//==============================================================================
bool MainComponent::keyPressed (const juce::KeyPress& key)
{
    if (key == juce::KeyPress::spaceKey)         { togglePlay();     return true; }
    if (key == juce::KeyPress::leftKey)          { seekBy (-5.0);    return true; }
    if (key == juce::KeyPress::rightKey)         { seekBy (5.0);     return true; }

    if (key == juce::KeyPress ('o', juce::ModifierKeys::ctrlModifier, 0))
    {
        chooseFiles();
        return true;
    }

    if (key == juce::KeyPress ('s', juce::ModifierKeys::ctrlModifier, 0))
    {
        savePlaylist();
        return true;
    }

    return false;
}

void MainComponent::fileDragEnter (const juce::StringArray&, int, int)    { setDragHighlight (true); }
void MainComponent::fileDragExit (const juce::StringArray&)               { setDragHighlight (false); }

void MainComponent::filesDropped (const juce::StringArray& paths, int, int)
{
    setDragHighlight (false);
    addFiles (paths, false);
}

void MainComponent::setDragHighlight (bool shouldShow)
{
    dragHighlight = shouldShow;
    repaint();
}

//==============================================================================
void MainComponent::paint (juce::Graphics& g)
{
    g.fillAll (Theme::background);
}

void MainComponent::paintOverChildren (juce::Graphics& g)
{
    if (dragHighlight)
    {
        g.setColour (Theme::accent);
        g.drawRect (getLocalBounds(), 2);
    }
}

void MainComponent::resized()
{
    auto area = getLocalBounds().reduced (16);

    title.setBounds (area.removeFromTop (28));
    info.setBounds (area.removeFromTop (20));
    area.removeFromTop (8);

    auto seekRow = area.removeFromTop (24);
    positionText.setBounds (seekRow.removeFromLeft (60));
    lengthText.setBounds (seekRow.removeFromRight (60));
    seekBar.setBounds (seekRow);
    area.removeFromTop (8);

    auto controls = area.removeFromTop (48);

    for (auto* button : { &previousButton, &playButton, &stopButton, &nextButton })
    {
        const auto size = button == &playButton ? 48 : 36;
        button->setBounds (controls.removeFromLeft (size).withSizeKeepingCentre (size, size));
        controls.removeFromLeft (8);
    }

    saveButton.setBounds (controls.removeFromRight (64).withSizeKeepingCentre (64, 28));
    controls.removeFromRight (8);
    addButton.setBounds (controls.removeFromRight (90).withSizeKeepingCentre (90, 28));
    controls.removeFromRight (10);
    volume.setBounds (controls.removeFromRight (juce::jmin (130, controls.getWidth() - 60)));
    volumeText.setBounds (controls.removeFromRight (60));

    area.removeFromTop (10);
    levelMeter.setBounds (area.removeFromTop (12));
    area.removeFromTop (8);
    playlistView.setBounds (area);
}
