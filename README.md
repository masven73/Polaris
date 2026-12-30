# Polaris

A simple audio player for Windows, built with C++ and [JUCE](https://juce.com). Plays MP3, WAV, Ogg Vorbis, Opus, FLAC and AIFF, and
opens and saves M3U playlists.

![Polaris playing an album](docs/screenshot.png)

## Download

Get `Polaris-<version>-Windows.zip` from the [Releases page](https://github.com/masven73/Polaris/releases) and unzip it.
It needs 64-bit Windows 10 or 11. Run `Polaris.exe` as it is, or install it: open a terminal in the unzipped folder
(right-click it, **Open in Terminal**) and run

    powershell -ExecutionPolicy Bypass -File Install.ps1

This installs Polaris for the current user, in `%LOCALAPPDATA%\Programs\Polaris`, with a Start menu shortcut, and adds it
to "Open with" for all the formats it plays. To make it the default player, choose the file types in
**Settings > Apps > Default apps > Polaris**. To update, close Polaris and do the same with the new version. Uninstall it
in **Settings > Apps > Installed apps**.

The app isn't code-signed, so Windows SmartScreen may warn the first time: choose **More info > Run anyway**.

## Using it

- Add music with **Add files...**, or drop files and folders on the window.
- Playlists (`.m3u`, `.m3u8`) are added the same way. Missing files and internet radio are left out, and so are playlists
  inside a folder you add, since their tracks are usually there too.
- **Save...** saves the list as a playlist. Tracks in the same folder, or below it, get relative paths, so you can move the
  folder with the playlist in it.
- Double-click a track to play it. The next one starts by itself; files that can't be played are skipped.
- **Previous** goes to the start of the track first, if more than 3 seconds have played.
- The meter above the list shows how loud the sound is, left above right, with the volume applied. The single light ahead
  is the highest peak of the last second. The right end is the loudest a sound card can play.

| Key | Does |
|---|---|
| Space | Play / pause |
| Left / Right | 5 seconds back / forward |
| Enter | Play the selected track |
| Delete | Remove the selected tracks from the list (never from the disk) |
| Ctrl+O | Add files |
| Ctrl+S | Save the list as a playlist |

Files can also be given on the command line or opened with "Open with" in Explorer; a running Polaris takes them over. Several files
opened at once are added sorted by name, and the first one plays.

## Building

Open `Polaris.slnx` in Visual Studio 2026 with the C++ desktop workload, or:

    "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe" Polaris.slnx /m /p:Configuration=Release /p:Platform=x64 /v:minimal /nologo

The app is `bin\<Config>\Polaris.exe`, the unit tests `bin\<Config>\Tests\Polaris_Tests.exe`.
`Install.ps1` also installs your own Release build, when it is run from the project folder. `MakeRelease.ps1` packs it for the
Releases page.

## Licence

Copyright (C) 2026 Mathias

Polaris is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public
License as published by the Free Software Foundation, version 3 or (at your option) any later version. It is distributed
in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE. See [LICENSE](LICENSE) for the full text.

Polaris is built with [JUCE](https://juce.com), which is included in `JUCE/` and used under its AGPLv3 option: see
[JUCE/LICENSE.md](JUCE/LICENSE.md).
