#include "FileSearch.h"

class FileSearchTests : public juce::UnitTest
{
public:
    FileSearchTests() : juce::UnitTest ("File search", "FileSearch") {}

    void runTest() override
    {
        const auto folder = juce::File::createTempFile ("PolarisSearch");

        for (auto* path : { "album/10.wav", "album/2.wav", "album/cover.jpg", "album/cd 2/1.wav", "z.wav", "a.wav", "notes.txt" })
            folder.getChildFile (path).create();

        const auto canOpen = [] (const juce::File& f) { return f.hasFileExtension ("wav"); };

        const auto search = [&] (const juce::StringArray& relativePaths, const std::function<bool()>& shouldStop)
        {
            juce::StringArray paths, found;

            for (const auto& path : relativePaths)
                paths.add (folder.getChildFile (path).getFullPathName());

            for (const auto& file : findFiles (paths, canOpen, shouldStop))
                found.add (file.getRelativePathFrom (folder).replaceCharacter ('\\', '/'));

            return found.joinIntoString (", ");
        };

        beginTest ("Folders are sorted, files keep their place, other files are left out");
        expectEquals (search ({ "z.wav", "album", "notes.txt", "a.wav" }, [] { return false; }),
                      juce::String ("z.wav, album/2.wav, album/10.wav, album/cd 2/1.wav, a.wav"));

        beginTest ("Stops in the middle of a folder");
        int calls = 0;
        expectEquals (search ({ "z.wav", "album" }, [&calls] { return ++calls > 3; }), juce::String());
        expectEquals (calls, 4);

        folder.deleteRecursively();
    }
};

static FileSearchTests fileSearchTests;
