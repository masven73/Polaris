#pragma once

#include <juce_core/juce_core.h>

//==============================================================================
// Reads and writes playlists on disk: M3U files, with the path of one track on each line
namespace PlaylistFile
{
    constexpr auto wildcard = "*.m3u8;*.m3u";

    bool isPlaylist (const juce::File& file);

    // The tracks in the order of the playlist, whether they exist or not. Leaves out internet addresses.
    juce::Array<juce::File> read (const juce::File& playlist);

    // Tracks in the playlist's folder, or below it, get relative paths, so the folder can be moved.
    // Returns false, and leaves an existing file as it was, if it can't be written.
    bool write (const juce::File& playlist, const juce::Array<juce::File>& tracks);
}
