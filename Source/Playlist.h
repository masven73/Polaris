#pragma once

#include <juce_core/juce_core.h>
#include <vector>

//==============================================================================
// The list of files and which of them is the current one. Knows nothing about sound or the GUI.
class Playlist
{
public:
    struct Track
    {
        juce::File file;
        bool failed = false;   // couldn't be opened the last time it was tried
    };

    int size() const noexcept                       { return (int) tracks.size(); }
    bool isValidIndex (int index) const noexcept    { return index >= 0 && index < size(); }
    const Track& getTrack (int index) const         { return tracks[(size_t) index]; }

    void add (const juce::Array<juce::File>& files);
    void remove (const juce::SparseSet<int>& rows);
    void setFailed (int index, bool failed)         { tracks[(size_t) index].failed = failed; }

    // The current track, or -1 (nothing chosen yet, or the current one was removed)
    int getCurrent() const noexcept                 { return current; }
    void setCurrent (int index) noexcept            { current = index; }

    // The neighbours of the current track, or -1 at the ends. If the current track was removed,
    // they are the tracks around the place where it was.
    int getNext() const noexcept;
    int getPrevious() const noexcept;

private:
    std::vector<Track> tracks;
    int current = -1;
    int gap = 0;   // without a current track: the index of the one to play next
};
