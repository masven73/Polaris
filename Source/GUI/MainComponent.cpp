#include "GUI/MainComponent.h"
#include "GUI/DarkLookAndFeel.h"
#include "FileSearch.h"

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

    previousButton.onClick = [this] { playPrevious(); };
    playButton.onClick     = [this] { togglePlay(); };
    stopButton.onClick     = [this] { player.stop(); updateControls(); };
    nextButton.onClick     = [this] { playNext(); };
    addButton.onClick      = [this] { chooseFiles(); };

    playlistView.onPlay   = [this] (int row) { playTrack (row); };
    playlistView.onRemove = [this] (const juce::SparseSet<int>& rows) { removeTracks (rows); };

    for (auto* child : std::initializer_list<juce::Component*> { &title, &info, &positionText, &seekBar, &lengthText,
                                                                 &previousButton, &playButton, &stopButton, &nextButton,
                                                                 &volumeText, &volume, &addButton, &playlistView })
        addAndMakeVisible (child);

    setWantsKeyboardFocus (true);
    setSize (600, 520);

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

    if (! files.isEmpty() && (startPlaying || ! player.isLoaded()))
        playTrack (firstNew);

    updateControls();
}

bool MainComponent::playTrack (int index)
{
    if (! playlist.isValidIndex (index))
        return false;

    const auto file = playlist.getTrack (index).file;
    const auto isOpen = player.load (file);

    playlist.setCurrent (index);
    playlist.setFailed (index, ! isOpen);
    loadedFile = isOpen ? file : juce::File();

    if (isOpen)
        player.play();

    playlistView.refresh();
    playlistView.showRow (index);
    updateControls();
    return isOpen;
}

// Files that can't be opened are skipped
void MainComponent::playNext()
{
    for (int index = playlist.getNext(); index >= 0; index = playlist.getNext())
        if (playTrack (index))
            return;
}

// Goes to the start of the track first, like most players, if it has played for a while
void MainComponent::playPrevious()
{
    if (player.getPosition() > 3.0 || playlist.getPrevious() < 0)
    {
        player.setPosition (0.0);
        updateControls();
        return;
    }

    for (int index = playlist.getPrevious(); index >= 0; index = playlist.getPrevious())
        if (playTrack (index))
            return;
}

void MainComponent::togglePlay()
{
    if (player.isPlaying())
        player.pause();
    else if (player.isLoaded())
        player.play();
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
    playlistView.refresh();
    updateControls();
}

void MainComponent::chooseFiles()
{
    chooser = std::make_unique<juce::FileChooser> ("Add audio files", juce::File::getSpecialLocation (juce::File::userMusicDirectory),
                                                   player.getWildcard());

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

    updateControls();
}

// Shows the player's state. Labels, sliders and buttons only repaint when something has changed.
void MainComponent::updateControls()
{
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

    title.setText (isLoaded ? loadedFile.getFileNameWithoutExtension() : juce::String ("Polaris"), juce::dontSendNotification);
    info.setText (deviceError.isNotEmpty() ? "No sound: " + deviceError
                                           : showSearch ? juce::String ("Looking for audio files...")
                                           : isLoaded ? loadedFile.getParentDirectory().getFullPathName()
                                                      : juce::String ("Nothing playing"),
                  juce::dontSendNotification);

    playButton.setIcon (player.isPlaying() ? IconButton::Icon::pause : IconButton::Icon::play);
    playButton.setEnabled (isLoaded || playlist.size() > 0);
    stopButton.setEnabled (isLoaded);
    previousButton.setEnabled (isLoaded || playlist.getPrevious() >= 0);
    nextButton.setEnabled (playlist.getNext() >= 0);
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

    addButton.setBounds (controls.removeFromRight (90).withSizeKeepingCentre (90, 28));
    controls.removeFromRight (10);
    volume.setBounds (controls.removeFromRight (juce::jmin (130, controls.getWidth() - 60)));
    volumeText.setBounds (controls.removeFromRight (60));

    area.removeFromTop (14);
    playlistView.setBounds (area);
}
