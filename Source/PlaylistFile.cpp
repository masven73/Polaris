#include "PlaylistFile.h"

namespace
{
    // Gives an empty File for an internet address
    juce::File findTrack (const juce::String& line, const juce::File& folder)
    {
        if (line.startsWithIgnoreCase ("file://"))
            return juce::URL ("file" + line.substring (4)).getLocalFile();

        if (line.contains ("://"))
            return {};

        const auto file = folder.getChildFile (line);

        // Some players, like VLC, write relative paths as in a web address: "My%20song.mp3"
        if (line.containsChar ('%') && ! file.existsAsFile())
        {
            const auto unescaped = folder.getChildFile (juce::URL::removeEscapeChars (line.replace ("+", "%2B")));

            if (unescaped.existsAsFile())
                return unescaped;
        }

        return file;
    }
}

bool PlaylistFile::isPlaylist (const juce::File& file)
{
    return file.hasFileExtension ("m3u8;m3u");
}

juce::Array<juce::File> PlaylistFile::read (const juce::File& playlist)
{
    juce::Array<juce::File> tracks;

    // Handles UTF-8, UTF-16 and, in old .m3u files, Windows' western European characters
    for (const auto& text : juce::StringArray::fromLines (playlist.loadFileAsString()))
    {
        const auto line = text.trim();

        if (line.isEmpty() || line.startsWithChar ('#'))   // # is a comment, or information like the title
            continue;

        const auto track = findTrack (line, playlist.getParentDirectory());

        if (track != juce::File())
            tracks.add (track);
    }

    return tracks;
}

bool PlaylistFile::write (const juce::File& playlist, const juce::Array<juce::File>& tracks)
{
    const auto folder = playlist.getParentDirectory();
    juce::String text ("#EXTM3U\n");

    for (const auto& track : tracks)
    {
        auto path = track.isAChildOf (folder) ? track.getRelativePathFrom (folder) : track.getFullPathName();

        // Would be read as a comment, or lose its space
        if (path.startsWithChar ('#') || path.startsWithChar (' '))
            path = ".\\" + path;

        text << path << "\n";
    }

    // Written to a temporary file first, which only replaces the playlist when it is complete
    juce::TemporaryFile temporary (playlist);
    return temporary.getFile().appendText (text, false, false, "\r\n") && temporary.overwriteTargetFileWithTemporary();
}
