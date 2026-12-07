# Creates a zipped release for the specified platform

param (
    [ValidateSet("x86", "x64", "arm64")]
    [string]$Platform = "x64"
)

$platforms = ("x86", "x64", "arm64")

if (!($platforms -contains $Platform)) {
    Write-Host "-p must be one of [$($platforms -join ", ")]." -f Red
    Exit 1
}

$exeDirName = if ($Platform -eq "x86") { "Win32" } else { $Platform }
$exePath = "..\visualstudio\release\$exeDirName\touch.exe"

if (-Not (Test-Path $exePath)) {
    Write-Host "Could not find '$exePath'." -f Red
    Exit 1
}

function Get-SoftwareVersion {
    $versionFile = "..\src\version.h"

    $defMajor = "#define VER_MAJOR"
    $defMinor = "#define VER_MINOR"
    $defPatch = "#define VER_PATCH"

    $major = $null
    $minor = $null
    $patch = $null

    Get-Content $versionFile | ForEach-Object {
        switch -Regex ($_) {
            "^$defMajor\s+(\d+)$" { $major = $Matches[1] }
            "^$defMinor\s+(\d+)$" { $minor = $Matches[1] }
            "^$defPatch\s+(\d+)$" { $patch = $Matches[1] }
        }
    }

    return "$major.$minor.$patch"
}

$ver = Get-SoftwareVersion

$filesToZip = @(
    $exePath,
    "..\share\scripts\*",
    "..\LICENSE",
    "..\README.md"
)

$zipOutPath = "touch-$ver-$Platform.zip"

Compress-Archive `
    -Path $filesToZip `
    -DestinationPath $zipOutPath `
    -Force

$zipSHA256 = (
    Get-FileHash `
        -Algorithm SHA256 `
        $zipOutPath
).Hash

Write-Host "Created archive: $zipOutPath" -f Green
Write-Host "SHA256 $zipSHA256"