# Polaris

Simple audio player for Windows (C++17, JUCE 9.0.6). README.md has the user guide and the build command.

## Code structure

- `Source/Main.cpp`: application and window.
- `Source/SingleInstance`: one running instance, which gets the files of others that are started (by Explorer).
- `Source/Playlist`: the list and the current track. No sound, no GUI.
- `Source/PlaylistFile`: reads and writes M3U playlists.
- `Source/FileSearch`: finds the audio files in folders and playlists. `MainComponent` runs it, and `Player::open`, on background
  threads, so slow drives do not freeze the window.
- `Source/Audio/Player`: opens and plays one file. Doesn't open the sound card, so the tests can pull its output.
- `Source/Audio/LevelMeasurer`: measures the sound on its way to the sound card, for `GUI/LevelMeter`.
- `Source/Audio/Mp3Reader`: corrects the length and seeking of JUCE's MP3 reader (see its header for why).
- `Source/GUI/`: `MainComponent` connects everything and owns the sound card; `PlaylistView`, `LevelMeter`,
  `IconButton`, `DarkLookAndFeel` (Northlight's colours).
- `Resources/`: the app icon (`Polaris.ico`, compiled in by `Polaris.rc`), drawn by `MakeIcon.ps1`: edit and rerun
  the script instead of editing the .ico.
- `Install.ps1`: installs the Release build for the current user and registers its file types. A new audio format
  must be added to its `$types`.
- `MakeRelease.ps1`: packs the Release build and its licences in `bin\Releases`, for a GitHub release (tag `vX.Y.Z`). The version
  is in `Source/Main.cpp`. New third-party code needs its licence in the script.
- `docs/screenshot.png`: for the README, with made-up tracks.
- `Polaris.props`: settings and JUCE flags shared by the projects: `Polaris` (static library with the code and JUCE),
  `Polaris_App` and `Polaris_Tests`.
- `Tests/`: `juce::UnitTest`s. `Tests/Data` has generated MP3 tones, since JUCE can't write MP3.

## Rules

- New source files go in `Polaris.vcxproj`, new test files in `Polaris_Tests.vcxproj`.
- A new JUCE module needs its .cpp/.c files in `Polaris.vcxproj` and a `JUCE_MODULE_AVAILABLE_` line in the props.
- Don't edit files in `JUCE/`.
- No file access, memory allocation or locks on the audio thread: files are decoded by the read-ahead thread.
- Follow the JUCE code style: space before parentheses, braces on their own line.
- After a change: build without warnings (close Polaris first) and run `bin\Debug\Tests\Polaris_Tests.exe`.
