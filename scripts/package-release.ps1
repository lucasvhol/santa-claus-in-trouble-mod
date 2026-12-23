# Puts the installer and its checksum in dist\. Stops if the version or the contents aren't fit for a release.
param([string]$Tag = "", [string]$BuildDir = "$PSScriptRoot\..\build\win32-relwithdebinfo", [string]$OutDir = "$PSScriptRoot\..\dist")
$ErrorActionPreference = "Stop"

$name = "Santa-Rosso-Definitive-Setup.exe"
$setup = Join-Path $BuildDir $name
$version = (Get-Item $setup).VersionInfo.ProductVersion
if ($Tag -and $Tag -ne "v$version") { throw "The tag is $Tag, but CMakeLists.txt says version $version." }

# The path of the PC it was built on has no place in it.
$text = [Text.Encoding]::GetEncoding(28591).GetString([IO.File]::ReadAllBytes($setup))
foreach ($private in @($env:USERPROFILE, (Resolve-Path "$PSScriptRoot\..").Path)) {
    if ($private -and $text.IndexOf($private, [StringComparison]::OrdinalIgnoreCase) -ge 0) { throw "The installer contains a local path." }
}

if (Test-Path $OutDir) { Remove-Item $OutDir -Recurse -Force }
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
Copy-Item $setup $OutDir
$hash = (Get-FileHash (Join-Path $OutDir $name) -Algorithm SHA256).Hash.ToLowerInvariant()
Set-Content (Join-Path $OutDir "SHA256SUMS.txt") "$hash  $name`n" -NoNewline   # LF, so sha256sum -c reads it too
Write-Host "Version $version, $hash"
