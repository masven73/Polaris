# Installs Polaris for the current user (no administrator rights needed): copies Polaris.exe to
# %LOCALAPPDATA%\Programs\Polaris, adds it to the Start menu and to Settings > Apps, and registers it for audio files and playlists.
# Close Polaris first, then run it in the folder of the unzipped download, or in the repository root after building Release:
#   powershell -ExecutionPolicy Bypass -File Install.ps1
# Run it again to update. Uninstall in Settings > Apps, or with -Uninstall.
# Windows only lets the user choose the default player: Settings > Apps > Default apps > Polaris.

param ([switch] $Uninstall)

$ErrorActionPreference = 'Stop'

$folder       = Join-Path $env:LOCALAPPDATA 'Programs\Polaris'
$exe          = Join-Path $folder 'Polaris.exe'
$script       = Join-Path $folder 'Install.ps1'   # a copy, for uninstalling
$shortcut     = Join-Path ([Environment]::GetFolderPath('Programs')) 'Polaris.lnk'
$classes      = 'HKCU:\Software\Classes'
$settings     = 'HKCU:\Software\Polaris'
$registered   = 'HKCU:\Software\RegisteredApplications'
$uninstallKey = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\Polaris'

$types = [ordered] @{
    '.mp3'  = 'MP3 audio'
    '.wav'  = 'WAV audio'
    '.bwf'  = 'Broadcast WAV audio'
    '.flac' = 'FLAC audio'
    '.ogg'  = 'Ogg Vorbis audio'
    '.opus' = 'Opus audio'
    '.aif'  = 'AIFF audio'
    '.aiff' = 'AIFF audio'
    '.m3u'  = 'M3U playlist'
    '.m3u8' = 'M3U playlist'
}

function Set-Value ([string] $key, [string] $name, $value)
{
    if (! (Test-Path $key)) { New-Item $key -Force | Out-Null }
    $type = if ($value -is [int]) { 'DWord' } else { 'String' }
    New-ItemProperty $key -Name $name -Value $value -PropertyType $type -Force | Out-Null
}

# Tells Explorer to read the file types and icons again
function Update-Explorer
{
    $shell = Add-Type -Name Shell -Namespace Polaris -PassThru -MemberDefinition `
        '[DllImport("shell32.dll")] public static extern void SHChangeNotify (int id, uint flags, IntPtr a, IntPtr b);'
    $shell::SHChangeNotify(0x08000000, 0, [IntPtr]::Zero, [IntPtr]::Zero)
}

if (Get-Process Polaris -ErrorAction Ignore | Where-Object { $_.Path -eq $exe })
{
    throw 'Polaris is running: close it first.'
}

if ($Uninstall)
{
    foreach ($type in $types.Keys)
    {
        Remove-ItemProperty "$classes\$type\OpenWithProgids" -Name "Polaris$type" -ErrorAction Ignore
        Remove-Item "$classes\Polaris$type" -Recurse -ErrorAction Ignore
    }

    Remove-ItemProperty $registered -Name 'Polaris' -ErrorAction Ignore
    Remove-Item "$settings\Capabilities" -Recurse -ErrorAction Ignore
    if ((Test-Path $settings) -and ! (Get-ChildItem $settings)) { Remove-Item $settings }
    Remove-Item $shortcut, $exe, $script -ErrorAction Ignore
    if ((Test-Path $folder) -and ! (Get-ChildItem $folder -Force)) { Remove-Item $folder }
    Remove-Item $uninstallKey -Recurse -ErrorAction Ignore
    Update-Explorer
    'Polaris is uninstalled.'
    return
}

if ($PSScriptRoot -eq $folder) { throw 'This is the installed copy: run Install.ps1 from the download or the repository.' }

$build = Join-Path $PSScriptRoot 'Polaris.exe'   # in the download
if (! (Test-Path $build)) { $build = Join-Path $PSScriptRoot 'bin\Release\Polaris.exe' }
if (! (Test-Path $build)) { throw "$build is missing: build Release first." }

New-Item $folder -ItemType Directory -Force | Out-Null
Copy-Item $build $exe -Force
Copy-Item $PSCommandPath $script -Force

$link = (New-Object -ComObject WScript.Shell).CreateShortcut($shortcut)
$link.TargetPath       = $exe
$link.WorkingDirectory = $folder
$link.Description      = 'Audio player'
$link.Save()

# One file type per extension, offered in "Open with" and in Default apps
foreach ($type in $types.Keys)
{
    $id = "Polaris$type"
    Set-Value "$classes\$id" '(default)' $types[$type]
    Set-Value "$classes\$id\Application" 'ApplicationName' 'Polaris'
    Set-Value "$classes\$id\DefaultIcon" '(default)' "`"$exe`",0"
    Set-Value "$classes\$id\shell\open" 'MultiSelectModel' 'Player'   # more than 15 files at once
    Set-Value "$classes\$id\shell\open\command" '(default)' "`"$exe`" `"%1`""
    Set-Value "$classes\$type\OpenWithProgids" $id ''
    Set-Value "$settings\Capabilities\FileAssociations" $type $id
}

Set-Value "$settings\Capabilities" 'ApplicationName' 'Polaris'
Set-Value "$settings\Capabilities" 'ApplicationDescription' 'A simple audio player'
Set-Value "$settings\Capabilities" 'ApplicationIcon' "$exe,0"
Set-Value $registered 'Polaris' 'Software\Polaris\Capabilities'

Set-Value $uninstallKey 'DisplayName' 'Polaris'
Set-Value $uninstallKey 'DisplayIcon' $exe
Set-Value $uninstallKey 'InstallLocation' $folder
Set-Value $uninstallKey 'EstimatedSize' ([int] ((Get-Item $exe).Length / 1KB))
Set-Value $uninstallKey 'UninstallString' "powershell.exe -NoProfile -ExecutionPolicy Bypass -File `"$script`" -Uninstall"
Set-Value $uninstallKey 'NoModify' 1
Set-Value $uninstallKey 'NoRepair' 1

Update-Explorer
"Polaris is installed in $folder."
'To make it the default player: Settings > Apps > Default apps > Polaris.'
