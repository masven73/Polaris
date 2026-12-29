# Polaris

A simple audio player for Windows, built with C++ and [JUCE](https://juce.com). Plays MP3, WAV, Ogg Vorbis, Opus, FLAC and AIFF.

## Using it

- Add music with **Add files...**, or drop files and folders on the window.
- Double-click a track to play it. The next one starts by itself; files that can't be played are skipped.
- **Previous** goes to the start of the track first, if more than 3 seconds have played.

| Key | Does |
|---|---|
| Space | Play / pause |
| Left / Right | 5 seconds back / forward |
| Enter | Play the selected track |
| Delete | Remove the selected tracks from the list (never from the disk) |
| Ctrl+O | Add files |

Files can also be given on the command line or opened with "Open with" in Explorer; a running Polaris takes them over. Several files
opened at once are added sorted by name, and the first one plays.

## Building

Open `Polaris.slnx` in Visual Studio 2026 with the C++ desktop workload, or:

    "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe" Polaris.slnx /m /p:Configuration=Release /p:Platform=x64 /v:minimal /nologo

The app is `bin\<Config>\Polaris.exe`, the unit tests `bin\<Config>\Tests\Polaris_Tests.exe`.

## Installing

Build Release, close Polaris and run this in the project folder (again to update):

    powershell -ExecutionPolicy Bypass -File Install.ps1

It installs for the current user, in `%LOCALAPPDATA%\Programs\Polaris`, with a Start menu shortcut, and adds Polaris to
"Open with" for all the formats it plays. To make it the default player, choose the file types in
**Settings > Apps > Default apps > Polaris**. Uninstall it in **Settings > Apps > Installed apps**.

## Licence

Copyright (C) 2026 masven73

Polaris is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public
License as published by the Free Software Foundation, version 3 or (at your option) any later version. It is distributed
in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE. See [LICENSE](LICENSE) for the full text.

Polaris is built with [JUCE](https://juce.com), which is included in `JUCE/` and used under its AGPLv3 option: see
[JUCE/LICENSE.md](JUCE/LICENSE.md).
