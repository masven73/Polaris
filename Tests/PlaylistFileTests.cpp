#include "FileSearch.h"
#include "PlaylistFile.h"

class PlaylistFileTests : public juce::UnitTest
{
public:
    PlaylistFileTests() : juce::UnitTest ("Playlist files", "PlaylistFile") {}

    void runTest() override
    {
        const auto folder = juce::File::createTempFile ("PolarisPlaylist");
        const auto music = folder.getChildFile ("music");
        const auto playlist = music.getChildFile ("list.m3u8");
        const auto aring = juce::String::fromUTF8 ("\xc3\xa5.wav");

        for (const auto& path : { juce::String ("b.wav"), juce::String ("a.wav"), juce::String ("cd 1/1+1 100%.wav"),
                                  juce::String ("#1.wav"), juce::String (" space.wav"), juce::String ("cover.jpg"), aring })
            music.getChildFile (path).create();

        const auto outside = folder.getChildFile ("outside.wav");
        outside.create();

        const auto canOpen = [] (const juce::File& f) { return f.hasFileExtension ("wav"); };

        // What gets into the list when these paths are opened
        const auto open = [&] (const juce::File& file)
        {
            juce::StringArray found;

            for (const auto& track : findFiles ({ file.getFullPathName() }, canOpen, [] { return false; }))
                found.add (track.getRelativePathFrom (music).replaceCharacter ('\\', '/'));

            return found.joinIntoString (", ");
        };

        beginTest ("Keeps its order and leaves out comments, addresses, missing and other files");
        playlist.replaceWithText ("#EXTM3U\r\n#EXTINF:12,Artist - Title\r\nb.wav\r\n\r\nhttp://example.com/radio.wav\r\n"
                                  "missing.wav\r\ncover.jpg\r\nlist.m3u8\r\na.wav\r\nb.wav");
        expectEquals (open (playlist), juce::String ("b.wav, a.wav, b.wav"));

        beginTest ("Relative, absolute and web style paths");
        const auto fullPath = outside.getFullPathName();
        playlist.replaceWithText ("..\\outside.wav\n./a.wav\n" + fullPath + "\n" + fullPath.substring (2) + "\n"
                                  + "file:///" + fullPath.replaceCharacter ('\\', '/') + "\n"
                                  + "cd%201/1+1%20100%25.wav\ncd 1/1+1 100%.wav\n");
        expectEquals (open (playlist), juce::String ("../outside.wav, a.wav, ../outside.wav, ../outside.wav, ../outside.wav, "
                                                     "cd 1/1+1 100%.wav, cd 1/1+1 100%.wav"));

        beginTest ("Text encodings");
        const auto oldPlaylist = music.getChildFile ("old.m3u");
        oldPlaylist.replaceWithData ("\xe5.wav", 5);
        expectEquals (open (oldPlaylist), aring);
        playlist.replaceWithData ("\xef\xbb\xbf\xc3\xa5.wav", 9);
        expectEquals (open (playlist), aring);

        beginTest ("Playlists in a folder are ignored");
        expectEquals (juce::StringArray::fromTokens (open (music), ",", "").size(), 6);

        beginTest ("Stops in the middle of a playlist");
        playlist.replaceWithText ("a.wav\nb.wav\na.wav\nb.wav\n");
        int calls = 0;
        expect (findFiles ({ playlist.getFullPathName() }, canOpen, [&calls] { return ++calls > 3; }).isEmpty());
        expectEquals (calls, 4);

        beginTest ("Reads back what it wrote");
        const juce::Array<juce::File> tracks { music.getChildFile ("b.wav"), outside, music.getChildFile ("cd 1/1+1 100%.wav"),
                                               music.getChildFile ("#1.wav"), music.getChildFile (" space.wav"),
                                               music.getChildFile (aring), music.getChildFile ("b.wav") };
        expect (PlaylistFile::write (playlist, tracks));
        expect (PlaylistFile::read (playlist) == tracks);

        beginTest ("Tracks move along with the folder, others keep their place");
        const auto moved = folder.getChildFile ("moved");
        expect (music.moveFileTo (moved));
        const auto movedTracks = PlaylistFile::read (moved.getChildFile ("list.m3u8"));
        expect (movedTracks[0] == moved.getChildFile ("b.wav"));
        expect (movedTracks[1] == outside);

        beginTest ("Reports when it can't write");
        expect (! PlaylistFile::write (outside.getChildFile ("list.m3u8"), tracks));   // a file instead of a folder
        const auto readOnly = moved.getChildFile ("list.m3u8");
        readOnly.setReadOnly (true);
        expect (! PlaylistFile::write (readOnly, {}));
        expect (PlaylistFile::read (readOnly) == movedTracks);
        readOnly.setReadOnly (false);

        folder.deleteRecursively();
    }
};

static PlaylistFileTests playlistFileTests;
