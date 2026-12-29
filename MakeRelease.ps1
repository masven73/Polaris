# Packs the Release build for the GitHub releases page, in bin\Releases:
#   Polaris-<version>-Windows.zip   the app, its installer and the licences of everything built into it
#   SHA256SUMS.txt                  the checksum of the zip
# Build Release first, then run from the repository root:
#   powershell -ExecutionPolicy Bypass -File MakeRelease.ps1
# The version is the one in Source\Main.cpp.

$ErrorActionPreference = 'Stop'

$exe = Join-Path $PSScriptRoot 'bin\Release\Polaris.exe'
if (! (Test-Path $exe)) { throw "$exe is missing: build Release first." }

$main = Get-Content (Join-Path $PSScriptRoot 'Source\Main.cpp') -Raw
if ($main -notmatch 'getApplicationVersion\(\) override\s*\{ return "([\d.]+)"') { throw 'No version found in Source\Main.cpp.' }
$name = "Polaris-$($Matches[1])-Windows"

$output = Join-Path $PSScriptRoot 'bin\Releases'
$folder = Join-Path $output $name
$zip    = "$folder.zip"
if (Test-Path $folder) { Remove-Item $folder -Recurse }
New-Item "$folder\Licences" -ItemType Directory -Force | Out-Null

Copy-Item $exe, (Join-Path $PSScriptRoot 'Install.ps1') $folder
Copy-Item (Join-Path $PSScriptRoot 'LICENSE') "$folder\LICENSE.txt"

# The third-party code in the JUCE modules that Polaris uses
$modules  = Join-Path $PSScriptRoot 'JUCE\modules'
$licences = [ordered] @{
    'JUCE'       = '..\LICENSE.md'
    'FLAC'       = 'juce_audio_formats\codecs\flac\Flac Licence.txt'
    'Ogg'        = 'juce_audio_formats\codecs\ogg\COPYING'
    'Vorbis'     = 'juce_audio_formats\codecs\vorbis\COPYING'
    'Opus'       = 'juce_audio_formats\codecs\opus\opus\COPYING'
    'opusfile'   = 'juce_audio_formats\codecs\opus\opusfile\COPYING'
    'libopusenc' = 'juce_audio_formats\codecs\opus\libopusenc\COPYING'
    'zlib'       = 'juce_core\zip\zlib\LICENSE'
    'HarfBuzz'   = 'juce_graphics\fonts\harfbuzz\COPYING'
    'SheenBidi'  = 'juce_graphics\unicode\sheenbidi\LICENSE'
    'LunaSVG'    = 'juce_graphics\drawables\lunasvg\LICENSE'
    'PlutoVG'    = 'juce_graphics\drawables\lunasvg\plutovg\LICENSE'
    'libpng'     = 'juce_graphics\image_formats\pnglib\LICENSE'
    'libjpeg'    = 'juce_graphics\image_formats\jpglib\README'
    'libwebp'    = 'juce_graphics\image_formats\libwebp\COPYING'
}

foreach ($library in $licences.Keys)
{
    Copy-Item (Join-Path $modules $licences[$library]) "$folder\Licences\$library.txt"
}

Compress-Archive $folder $zip -Force
$hash = (Get-FileHash $zip -Algorithm SHA256).Hash.ToLower()
[System.IO.File]::WriteAllText((Join-Path $output 'SHA256SUMS.txt'), "$hash  $name.zip`n")

"Wrote $zip and SHA256SUMS.txt"
