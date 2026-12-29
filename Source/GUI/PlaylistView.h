#pragma once

#include "Playlist.h"
#include <juce_gui_basics/juce_gui_basics.h>

//==============================================================================
// Shows a Playlist. Reports what the user wants done instead of doing it.
class PlaylistView : public juce::Component,
                     private juce::ListBoxModel
{
public:
    explicit PlaylistView (const Playlist& playlistToShow);
    ~PlaylistView() override;

    std::function<void (int)> onPlay;                              // double-click or Enter
    std::function<void (const juce::SparseSet<int>&)> onRemove;    // Delete

    void refresh();                 // call after changing the playlist
    void clearSelection()           { list.deselectAllRows(); }
    void showRow (int row)          { list.scrollToEnsureRowIsOnscreen (row); }
    int getSelectedRow() const      { return list.getSelectedRow(); }

    void resized() override;
    void paintOverChildren (juce::Graphics&) override;

private:
    int getNumRows() override;
    void paintListBoxItem (int row, juce::Graphics&, int width, int height, bool isSelected) override;
    void listBoxItemDoubleClicked (int row, const juce::MouseEvent&) override;
    void returnKeyPressed (int row) override;
    void deleteKeyPressed (int) override;

    const Playlist& playlist;
    juce::ListBox list { "Playlist", this };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PlaylistView)
};
