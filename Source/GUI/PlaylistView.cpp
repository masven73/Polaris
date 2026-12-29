#include "GUI/PlaylistView.h"
#include "GUI/DarkLookAndFeel.h"

PlaylistView::PlaylistView (const Playlist& playlistToShow)
    : playlist (playlistToShow)
{
    list.setRowHeight (28);
    list.setMultipleSelectionEnabled (true);
    addAndMakeVisible (list);
}

PlaylistView::~PlaylistView()
{
    list.setModel (nullptr);
}

void PlaylistView::refresh()
{
    list.updateContent();
    list.repaint();
    repaint();
}

void PlaylistView::resized()
{
    list.setBounds (getLocalBounds());
}

void PlaylistView::paintOverChildren (juce::Graphics& g)
{
    if (playlist.size() > 0)
        return;

    g.setColour (Theme::dimText);
    g.setFont (juce::Font (juce::FontOptions (16.0f)));
    g.drawText ("Drop audio files or folders here", getLocalBounds(), juce::Justification::centred);
}

int PlaylistView::getNumRows()
{
    return playlist.size();
}

void PlaylistView::paintListBoxItem (int row, juce::Graphics& g, int width, int height, bool isSelected)
{
    if (! playlist.isValidIndex (row))
        return;

    if (isSelected)
        g.fillAll (Theme::accent.withAlpha (0.18f));

    const auto& track = playlist.getTrack (row);
    const auto isCurrent = row == playlist.getCurrent();
    auto area = juce::Rectangle<int> (width, height).reduced (10, 0);

    g.setFont (juce::Font (juce::FontOptions (13.0f)));
    g.setColour (Theme::dimText);
    g.drawText (juce::String (row + 1), area.removeFromLeft (34), juce::Justification::centredLeft);
    g.drawText (track.failed ? juce::String ("can't be played")
                             : track.file.getFileExtension().substring (1).toUpperCase(),
                area.removeFromRight (100), juce::Justification::centredRight);

    g.setFont (juce::Font (juce::FontOptions (15.0f)));
    g.setColour (track.failed ? Theme::error : isCurrent ? Theme::accent : Theme::text);
    g.drawText (track.file.getFileNameWithoutExtension(), area, juce::Justification::centredLeft);
}

void PlaylistView::listBoxItemDoubleClicked (int row, const juce::MouseEvent&)
{
    if (onPlay != nullptr)
        onPlay (row);
}

void PlaylistView::returnKeyPressed (int row)
{
    if (onPlay != nullptr && playlist.isValidIndex (row))
        onPlay (row);
}

void PlaylistView::deleteKeyPressed (int)
{
    if (onRemove != nullptr)
        onRemove (list.getSelectedRows());
}
