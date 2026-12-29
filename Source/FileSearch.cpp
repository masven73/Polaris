#include "FileSearch.h"
#include "PlaylistFile.h"
#include <algorithm>

juce::Array<juce::File> findFiles (const juce::StringArray& paths,
                                   const std::function<bool (const juce::File&)>& canOpen,
                                   const std::function<bool()>& shouldStop)
{
    juce::Array<juce::File> files;

    for (const auto& path : paths)
    {
        if (shouldStop())
            return {};

        const auto file = juce::File::getCurrentWorkingDirectory().getChildFile (path);

        if (PlaylistFile::isPlaylist (file) && file.existsAsFile())
        {
            for (const auto& track : PlaylistFile::read (file))
            {
                if (shouldStop())
                    return {};

                if (canOpen (track) && track.existsAsFile())
                    files.add (track);
            }

            continue;
        }

        if (! file.isDirectory())
        {
            if (canOpen (file))
                files.add (file);

            continue;
        }

        juce::Array<juce::File> found;

        for (const auto& entry : juce::RangedDirectoryIterator (file, true, "*", juce::File::findFiles))
        {
            if (shouldStop())
                return {};

            if (canOpen (entry.getFile()))
                found.add (entry.getFile());
        }

        std::sort (found.begin(), found.end(), [] (const juce::File& a, const juce::File& b)
        {
            return a.getFullPathName().compareNatural (b.getFullPathName()) < 0;
        });

        files.addArray (found);
    }

    return files;
}
