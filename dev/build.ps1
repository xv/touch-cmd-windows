# General-purpose MSBuild build script
#
# The script works with either a full Visual Studio IDE installation that 
# includes the MSBuild component or with a standalone Build Tools installation
#
# vswhere.exe requires Visual Studio/Build Tools 2017 and later
 
param (
    [ValidateSet("debug", "release")]
    [string]$Configuration = "release",

    [ValidateSet("x86", "x64", "arm64")]
    [string]$Platform = "x64",

    [ValidateSet("quiet", "minimal", "normal", "detailed", "diagnostic")]
    [string]$BuildVerbosity = "minimal"
)

$vsLocatorPath = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"

if (!(Test-Path -Path $vsLocatorPath)) {
    Write-Host "Could not find '$vsLocatorPath'." -f Red
    Exit 1
}

$vsProductIds = "BuildTools", "Community", "Professional", "Enterprise" |  ForEach-Object { 
    "Microsoft.VisualStudio.Product.$_" 
}

$vsInstallPath = $null

foreach ($productId in $vsProductIds) {
    $path = & $vsLocatorPath `
        -latest `
        -products $productId `
        -requires "Microsoft.Component.MSBuild" `
        -property "installationPath"

    if ($path) {
        $vsInstallPath = $path
        break
    }
}

if (!$vsInstallPath) {
    Write-Host "No suitable MSBuild installation was found." -f Red
    Exit 1
}

Import-Module (Get-ChildItem $vsInstallPath `
    -Recurse -File `
    -Filter Microsoft.VisualStudio.DevShell.dll
).FullName -ErrorAction Stop

Write-Host "Entering Visual Studio Developer Shell..." -f Blue

Enter-VsDevShell `
    -VsInstallPath $vsInstallPath `
    -SkipAutomaticLocation `
    -DevCmdArguments "-arch=x64 -no_logo"

Write-Host "Creating a $Configuration build for $Platform..." -f Blue

MSBuild -nologo -verbosity:$BuildVerbosity -noWarn:C5105 `
    "..\visualstudio\touch.slnx" `
    "/p:configuration=$Configuration" `
    "/p:platform=$Platform" `
    "/t:clean;restore;build"