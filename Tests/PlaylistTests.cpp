#include "Playlist.h"

class PlaylistTests : public juce::UnitTest
{
public:
    PlaylistTests() : juce::UnitTest ("Playlist", "Playlist") {}

    void runTest() override
    {
        beginTest ("Next and previous stop at the ends");
        {
            auto list = create (3);
            expectEquals (list.getNext(), 0);
            expectEquals (list.getPrevious(), -1);
            list.setCurrent (0);
            expectEquals (list.getNext(), 1);
            expectEquals (list.getPrevious(), -1);
            list.setCurrent (2);
            expectEquals (list.getNext(), -1);
            expectEquals (list.getPrevious(), 1);
        }

        beginTest ("The current track stays the same when others are removed");
        {
            auto list = create (6);
            list.setCurrent (3);
            list.remove (rows ({ 0, 2, 4 }));
            expectEquals (list.size(), 3);
            expectEquals (list.getCurrent(), 1);
            expectEquals (list.getTrack (1).file.getFileName(), juce::String ("3.wav"));
        }

        beginTest ("Removing the current track: next and previous are its old neighbours");
        {
            auto list = create (6);
            list.setCurrent (3);
            list.remove (rows ({ 1, 3 }));
            expectEquals (list.getCurrent(), -1);
            expectEquals (list.getTrack (list.getNext()).file.getFileName(), juce::String ("4.wav"));
            expectEquals (list.getTrack (list.getPrevious()).file.getFileName(), juce::String ("2.wav"));

            list.remove (rows ({ 0 }));
            expectEquals (list.getTrack (list.getNext()).file.getFileName(), juce::String ("4.wav"));
        }

        beginTest ("Removing everything");
        {
            auto list = create (2);
            list.setCurrent (1);
            list.remove (rows ({ 0, 1 }));
            expectEquals (list.size(), 0);
            expectEquals (list.getNext(), -1);
            expectEquals (list.getPrevious(), -1);
        }
    }

private:
    static Playlist create (int numTracks)
    {
        juce::Array<juce::File> files;

        for (int i = 0; i < numTracks; ++i)
            files.add (juce::File ("C:\\Music").getChildFile (juce::String (i) + ".wav"));

        Playlist list;
        list.add (files);
        return list;
    }

    static juce::SparseSet<int> rows (std::initializer_list<int> indices)
    {
        juce::SparseSet<int> set;

        for (auto i : indices)
            set.addRange ({ i, i + 1 });

        return set;
    }
};

static PlaylistTests playlistTests;
